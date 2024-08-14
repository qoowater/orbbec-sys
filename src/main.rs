#![allow(non_upper_case_globals)]
#![allow(non_camel_case_types)]
#![allow(non_snake_case)]
use std::{thread, time};
// Re-export the generated bindings
include!(concat!(env!("OUT_DIR"), "/bindings.rs"));

fn main() {
    println!("Hello, world!");

    unsafe {
        let depth_camera_t = camera_create();
        let mut n = 1;
        while n < 101 {
            let pcl = camera_get_pcl(depth_camera_t);
            let payload = unsafe { pcl.payload.as_slice(pcl.len) };

            println!("pcl sz: {}", pcl.len);
            n += 1;
            let ten_millis = time::Duration::from_millis(100);
            thread::sleep(ten_millis);
        }
    };
}
