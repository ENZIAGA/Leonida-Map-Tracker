//! The library PengVIn loads when its launcher built the mod with cargo (Cargo.toml): PengVIn calls
//! pengvin_mod_entry, which hands over to the mod's C++ entry point (entry.cpp, built by build.rs under the
//! name leonida_mod_entry). build.sh builds the same library without Rust, where entry.cpp is the entry point.

use std::ffi::c_void;

extern "C" {
    fn leonida_mod_entry(host: *const c_void, callbacks: *mut c_void) -> bool;
}

/// # Safety
/// Called by PengVIn only, with its host interface and the callbacks to fill (sdk/pengvin_mod.h).
#[no_mangle]
pub unsafe extern "C" fn pengvin_mod_entry(host: *const c_void, callbacks: *mut c_void) -> bool {
    leonida_mod_entry(host, callbacks)
}
