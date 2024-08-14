#![allow(non_upper_case_globals)]
#![allow(non_camel_case_types)]
#![allow(non_snake_case)]
use ctrlc;
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::Arc;
use std::{thread, time};
// Re-export the generated bindings
include!(concat!(env!("OUT_DIR"), "/bindings.rs"));

fn main() {
    println!("Hello, world!");

    let running = Arc::new(AtomicBool::new(true));
    let r = running.clone();

    // ctrlc::set_handler(move || {
    //     r.store(false, Ordering::SeqCst);
    //     println!("received Ctrl+C!");
    // })
    // .expect("Error setting Ctrl-C handler");

    unsafe {
        let depth_camera = camera_create();
        let frame_buf = frame_buf_create(640 * 480);
        let mut n = 1;
        while running.load(Ordering::SeqCst) {
            let count = camera_get_pcl(depth_camera, frame_buf);
            if count > 0 {
                let payload = (*frame_buf).payload.as_slice(count as usize);

                println!(
                    "{} pcl sz: {} payload[0]:[{},{},{}]",
                    n,
                    (*frame_buf).len,
                    payload[0].x,
                    payload[0].y,
                    payload[0].z
                );
                n += 1;
                let ten_millis = time::Duration::from_millis(100);
                thread::sleep(ten_millis);
            } else {
                println!("no pcl data");
            }
        }

        frame_buf_free(frame_buf);
        camera_destroy(depth_camera);
    };
}
