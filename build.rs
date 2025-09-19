#![allow(
    non_upper_case_globals,
    non_camel_case_types,
    non_snake_case,
    dead_code
)]

extern crate bindgen;
extern crate cmake;

use build_target;
use cmake::Config;
use std::env;
use std::path::Path;
use std::path::PathBuf;
fn main() {
    let dir = env::var("CARGO_MANIFEST_DIR").unwrap();
    // panic!(
    //     "current build target: {:#?}",
    //     build_target::target().unwrap()
    // );

    let arch = build_target::target_arch().unwrap();
    match arch {
        build_target::Arch::AARCH64 => println!(
            "cargo:rustc-link-search=native={}",
            Path::new(&dir).join("src/OrbbecSDK/lib/arm64/").display()
        ),
        build_target::Arch::ARM => println!(
            "cargo:rustc-link-search=native={}",
            Path::new(&dir).join("src/OrbbecSDK/lib/arm32/").display()
        ),
        build_target::Arch::X86_64 => println!(
            "cargo:rustc-link-search=native={}",
            Path::new(&dir)
                .join("src/OrbbecSDK/lib/linux_x64/")
                .display()
        ),
        build_target::Arch::X86 => println!(
            "cargo:rustc-link-search=native={}",
            Path::new(&dir)
                .join("src/OrbbecSDK/lib/linux_x86/")
                .display()
        ),
        _ => todo!(),
    }
    // println!(
    //     "cargo:rustc-link-search=native={}",
    //     Path::new(&dir).join("src/OrbbecSDK/lib/arm64/").display()
    // );

    let dst = Config::new("src/liborbberpcl").build();

    println!("cargo:rustc-link-search=native={}/lib", dst.display());

    println!("cargo:rustc-link-lib=static=orbberpcl");
    println!("cargo:rustc-link-lib=dylib=OrbbecSDK");

    // The bindgen::Builder is the main entry point
    // to bindgen, and lets you build up options for
    // the resulting bindings.
    let mut builder = bindgen::Builder::default()
        // The input header we would like to generate
        // bindings for.
        .header("src/liborbberpcl/include/wrap_depth_camera.hpp")
        // Tell cargo to invalidate the built crate whenever any of the
        // included header files changed.
        .parse_callbacks(Box::new(bindgen::CargoCallbacks));

    // Add target-specific clang arguments
    match arch {
        build_target::Arch::AARCH64 => {
            builder = builder.clang_args(&[
                "-x", "c++",
                "-std=c++11",
                "-I/usr/aarch64-linux-gnu/include/c++/9",
                "-I/usr/aarch64-linux-gnu/include/c++/9/aarch64-linux-gnu",
                "-I/usr/aarch64-linux-gnu/include",
                "-I/usr/include/aarch64-linux-gnu",
            ]);
        },
        build_target::Arch::ARM => {
            builder = builder.clang_args(&[
                "-x", "c++",
                "-std=c++11",
                "-I/usr/arm-linux-gnueabihf/include/c++/9",
                "-I/usr/arm-linux-gnueabihf/include/c++/9/arm-linux-gnueabihf",
                "-I/usr/arm-linux-gnueabihf/include",
                "-I/usr/include/arm-linux-gnueabihf",
            ]);
        },
        _ => {
            builder = builder.clang_args(&["-x", "c++", "-std=c++11"]);
        }
    }

    let bindings = builder
        // Finish the builder and generate the bindings.
        .generate()
        // Unwrap the Result and panic on failure.
        .expect("Unable to generate bindings");

    // Write the bindings to the $OUT_DIR/bindings.rs file.
    let out_path = PathBuf::from(env::var("OUT_DIR").unwrap());
    bindings
        .write_to_file(out_path.join("bindings.rs"))
        .expect("Couldn't write bindings!");
}
