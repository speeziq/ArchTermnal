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

mod config;

use std::ffi::CString;
use std::ffi::OsString;
use std::process::ExitCode;

#[repr(C)]
struct ArchTermConfig {
    font_family: *const std::ffi::c_char,
    font_size: f64,
    scrollback_lines: i64,
    theme: i32,
}

unsafe extern "C" {
    fn archterm_ui_run(config: *const ArchTermConfig) -> i32;
}

enum CliCommand {
    Launch,
    Help,
    Version,
}

fn main() -> ExitCode {
    let arguments = std::env::args_os().skip(1).collect::<Vec<_>>();
    match parse_args(&arguments) {
        Ok(CliCommand::Help) => {
            print_help();
            return ExitCode::SUCCESS;
        }
        Ok(CliCommand::Version) => {
            println!("ArchTermnal {}", env!("CARGO_PKG_VERSION"));
            return ExitCode::SUCCESS;
        }
        Ok(CliCommand::Launch) => {}
        Err(error) => {
            eprintln!("ArchTermnal: {error}\nTry `archtermnal --help` for usage.");
            return ExitCode::from(2);
        }
    }

    match run() {
        Ok(()) => ExitCode::SUCCESS,
        Err(error) => {
            eprintln!("ArchTermnal: {error}");
            ExitCode::FAILURE
        }
    }
}

fn parse_args(arguments: &[OsString]) -> Result<CliCommand, String> {
    match arguments {
        [] => Ok(CliCommand::Launch),
        [argument] if argument == "--help" || argument == "-h" => Ok(CliCommand::Help),
        [argument] if argument == "--version" || argument == "-V" => Ok(CliCommand::Version),
        [argument, ..] => Err(format!(
            "unexpected argument `{}`",
            argument.to_string_lossy()
        )),
    }
}

fn print_help() {
    println!(
        "ArchTermnal - a GTK terminal emulator for Arch Linux\n\
         \n\
         Usage: archtermnal [OPTIONS]\n\
         \n\
         Options:\n\
           -h, --help       Show this help message\n\
           -V, --version    Show version information"
    );
}

fn run() -> Result<(), String> {
    let settings = config::Config::load()?;
    let font_family = CString::new(settings.font_family.as_str())
        .map_err(|_| "font_family cannot contain a NUL byte".to_owned())?;

    let ui_config = ArchTermConfig {
        font_family: font_family.as_ptr(),
        font_size: settings.font_size,
        scrollback_lines: settings.scrollback_lines,
        theme: settings.theme.as_ffi_value(),
    };

    // The Rust-owned config and font string stay alive for the entire GTK run.
    let status = unsafe { archterm_ui_run(&ui_config) };
    if status != 0 {
        Err(format!("GTK application exited with status {status}"))
    } else {
        Ok(())
    }
}

#[no_mangle]
pub extern "C" fn archterm_config_save_theme(theme: i32) -> i32 {
    let theme = match theme {
        0 => config::Theme::Dark,
        1 => config::Theme::Light,
        _ => {
            eprintln!("ArchTermnal: received an unsupported theme value");
            return 1;
        }
    };

    match config::Config::save_theme(&theme) {
        Ok(()) => 0,
        Err(error) => {
            eprintln!("ArchTermnal: could not save theme: {error}");
            1
        }
    }
}

#[cfg(test)]
mod tests {
    use super::{parse_args, CliCommand};
    use std::ffi::OsString;

    #[test]
    fn parses_help_and_version_without_starting_the_ui() {
        assert!(matches!(
            parse_args(&[OsString::from("--help")]),
            Ok(CliCommand::Help)
        ));
        assert!(matches!(
            parse_args(&[OsString::from("--version")]),
            Ok(CliCommand::Version)
        ));
    }

    #[test]
    fn rejects_unknown_command_line_arguments() {
        assert!(parse_args(&[OsString::from("--unknown")]).is_err());
    }
}
