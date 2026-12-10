// MIT License
//
// Copyright (c) Speeziq
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

use std::env;
use std::path::PathBuf;
use std::process::Command;

fn main() {
    let gtk_vte = pkg_config::Config::new()
        .atleast_version("0.78")
        .probe("vte-2.91-gtk4")
        .expect("GTK 4 and VTE 4 development files are required");

    let output =
        PathBuf::from(env::var_os("OUT_DIR").expect("Cargo must provide an OUT_DIR for resources"));
    let resources = output.join("archtermnal-resources.c");
    let status = Command::new("glib-compile-resources")
        .arg("--sourcedir=.")
        .arg("--generate-source")
        .arg(format!("--target={}", resources.display()))
        .arg("archtermnal.gresource.xml")
        .status()
        .expect("glib-compile-resources is required to embed the application icon");
    assert!(status.success(), "failed to compile application resources");

    let mut native = cc::Build::new();
    native
        .file("native/ui.c")
        .file("native/terminal.c")
        .file("native/actions.c")
        .file("native/dialogs.c")
        .file(resources)
        .include("native")
        .flag_if_supported("-std=c11")
        .warnings(true);
    for include_path in gtk_vte.include_paths {
        native.include(include_path);
    }
    native.compile("archtermnal_ui");

    println!("cargo:rerun-if-changed=native/ui.c");
    println!("cargo:rerun-if-changed=native/terminal.c");
    println!("cargo:rerun-if-changed=native/actions.c");
    println!("cargo:rerun-if-changed=native/dialogs.c");
    println!("cargo:rerun-if-changed=native/archtermnal.h");
    println!("cargo:rerun-if-changed=native/app.h");
    println!("cargo:rerun-if-changed=archtermnal.gresource.xml");
    println!("cargo:rerun-if-changed=assets/archtermnal.svg");
}
