use egg::*;
use std::ffi::{c_char, c_void, CStr, CString};

define_language! { 
    pub enum L { 
        "0" = Zero,
    }
}

// Cf. https://doc.rust-lang.org/stable/std/ffi/struct.CStr.html#examples
fn c_str_to_string(c_str: *const c_char) -> String {
    let str = unsafe { CStr::from_ptr(c_str) };
    String::from_utf8_lossy(str.to_bytes()).to_string()
}

// TODO: I think this is a memory leak right now.
fn string_to_c_str(str: String) -> *const c_char {
    let expl_c_str = CString::new(str).expect("conversion of Rust-string to C-string failed");
    expl_c_str.into_raw()
}

#[repr(C)]
pub struct CStringArray {
    ptr: *const *const c_char,
    len: usize, 
}

impl CStringArray {

    fn to_vec(&self) -> Vec<String> {
        let slice = unsafe { std::slice::from_raw_parts(self.ptr, self.len) };
        slice.iter().map(|&str_ptr| c_str_to_string(str_ptr)).collect()
    }
}

#[repr(C)]
pub struct EggResult {
    success: bool,
    info: *const c_char,
    egraph: Option<Box<EGraph<L, ()>>>
}

#[no_mangle]
pub extern "C" fn run_egg(flag: bool, input: CStringArray, _env: *const c_void) -> EggResult {
    let input  = input.to_vec();
    let egraph = EGraph::default();

    EggResult {
        success: flag,
        info: string_to_c_str(format!("{:?}", input)),
        egraph: Some(Box::new(egraph))
    }
}

#[no_mangle]
pub unsafe extern "C" fn query_egraph(egraph: *mut EGraph<L, ()>, query: *const c_char) -> EggResult {
    let _ = egraph.as_mut().unwrap();
    
    EggResult {
        success: true,
        info: query,
        egraph: None,
    }
}

#[no_mangle]
pub unsafe extern "C" fn free_egraph(egraph: *mut EGraph<L, ()>) {
    if !egraph.is_null() { drop(Box::from_raw(egraph)); }
}