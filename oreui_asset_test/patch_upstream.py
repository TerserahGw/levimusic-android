#!/usr/bin/env python3
"""Turn the pinned Patch-Ore-UI source into a self-contained gameplay probe."""

from pathlib import Path


upstream = Path(__import__("sys").argv[1]).resolve()
aasset_path = upstream / "src" / "aasset.rs"
lib_path = upstream / "src" / "lib.rs"

aasset = aasset_path.read_text(encoding="utf-8")
helper_anchor = "fn load_custom_hbui_folder() -> Option<HashMap<String, Vec<u8>>> {"
if helper_anchor not in aasset:
    raise SystemExit("Pinned Patch-Ore-UI helper anchor is missing")

helper = r'''
const LEVIMUSIC_PROBE: &str = r#"<script id="levimusic-oreui-asset-hook-test">
(function(){
  if(window.__LEVIMUSIC_OREUI_ASSET_HOOK_TEST)return;
  window.__LEVIMUSIC_OREUI_ASSET_HOOK_TEST=true;
  function show(){
    if(document.getElementById('levimusic-oreui-asset-hook-badge'))return;
    var badge=document.createElement('div');
    badge.id='levimusic-oreui-asset-hook-badge';
    badge.textContent='LeviMusic OreUI asset hook active';
    badge.style.cssText='position:fixed;z-index:2147483647;top:18px;left:50%;transform:translateX(-50%);padding:10px 16px;border:2px solid #b8ffcf;border-radius:12px;background:#10251eeF;color:#e9fff0;font:700 14px Arial,sans-serif;box-shadow:0 8px 24px #0009;pointer-events:none';
    (document.body||document.documentElement).appendChild(badge);
  }
  if(document.readyState==='loading')document.addEventListener('DOMContentLoaded',show);else show();
})();
</script>"#;

fn is_levimusic_probe_target(path: &Path) -> bool {
    matches!(
        path.to_str(),
        Some("gui/dist/hbui/gameplay.html")
            | Some("gui/dist/hbui/gameplay-react.html")
            | Some("gui/dist/hbui/gameplay-solid.html")
    )
}

fn inject_levimusic_probe(original: Vec<u8>) -> Vec<u8> {
    let mut html = String::from_utf8_lossy(&original).into_owned();
    if html.contains("levimusic-oreui-asset-hook-test") {
        return html.into_bytes();
    }
    if let Some(index) = html.rfind("</body>") {
        html.insert_str(index, LEVIMUSIC_PROBE);
    } else {
        html.push_str(LEVIMUSIC_PROBE);
    }
    html.into_bytes()
}

'''
aasset = aasset.replace(helper_anchor, helper + helper_anchor, 1)

open_anchor = """    let stripped = match c_path.strip_prefix(\"assets/\") {
        Ok(yay) => yay,
        Err(_) => c_path,
    };
"""
if open_anchor not in aasset:
    raise SystemExit("Pinned Patch-Ore-UI open anchor is missing")

probe_open = r'''

    // Read and patch only the three exact gameplay entry documents. The
    // original asset remains the source; no Mojang file is redistributed.
    if is_levimusic_probe_target(stripped) {
        let aasset = unsafe { ndk_sys::AAssetManager_open(man, fname, mode) };
        if !aasset.is_null() {
            let length = unsafe { ndk_sys::AAsset_getLength64(aasset) };
            if length > 0 && length <= 1024 * 1024 {
                let mut original = vec![0u8; length as usize];
                let read = unsafe {
                    ndk_sys::AAsset_read(
                        aasset,
                        original.as_mut_ptr().cast(),
                        original.len(),
                    )
                };
                if read > 0 {
                    original.truncate(read as usize);
                    let patched = inject_levimusic_probe(original);
                    get_wanted_assets()
                        .lock()
                        .unwrap()
                        .insert(AAssetPtr(aasset), Cursor::new(patched));
                    return aasset;
                }
            }
            unsafe { ndk_sys::AAsset_close(aasset) };
        }
    }
'''
aasset = aasset.replace(open_anchor, open_anchor + probe_open, 1)
aasset_path.write_text(aasset, encoding="utf-8")

lib = lib_path.read_text(encoding="utf-8")
old_main = '''fn main() {
    let addr = find_signatures_using_pl_lib().expect("No signature was found");
    rpm_ctor::hook_address(addr as *mut u8);
    hook_aaset();
}
'''
new_main = '''fn main() {
    // The gameplay asset probe needs only the AAsset PLT hooks. Resource-pack
    // manager discovery remains optional so a changed OreUI-config signature
    // cannot prevent this exact-build diagnostic from starting.
    hook_aaset();
    if let Some(addr) = find_signatures_using_pl_lib() {
        rpm_ctor::hook_address(addr as *mut u8);
    }
}
'''
if old_main not in lib:
    raise SystemExit("Pinned Patch-Ore-UI main anchor is missing")
lib_path.write_text(lib.replace(old_main, new_main, 1), encoding="utf-8")

print("Prepared self-contained LeviMusic OreUI asset-hook probe")
