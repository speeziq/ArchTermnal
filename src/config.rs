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
use std::fs;
use std::path::PathBuf;

#[derive(Debug, PartialEq)]
pub struct Config {
    pub font_family: String,
    pub font_size: f64,
    pub scrollback_lines: i64,
    pub theme: Theme,
}

#[derive(Debug, PartialEq)]
pub enum Theme {
    Dark,
    Light,
}

impl Theme {
    pub fn as_ffi_value(&self) -> i32 {
        match self {
            Self::Dark => 0,
            Self::Light => 1,
        }
    }

    fn as_config_value(&self) -> &'static str {
        match self {
            Self::Dark => "dark",
            Self::Light => "light",
        }
    }
}

impl Default for Config {
    fn default() -> Self {
        Self {
            font_family: "monospace".to_owned(),
            font_size: 10.0,
            scrollback_lines: 20_000,
            theme: Theme::Dark,
        }
    }
}

impl Config {
    pub fn load() -> Result<Self, String> {
        let Some(path) = config_path() else {
            return Ok(Self::default());
        };

        match fs::read_to_string(&path) {
            Ok(contents) => {
                Self::parse(&contents).map_err(|error| format!("{}: {error}", path.display()))
            }
            Err(error) if error.kind() == std::io::ErrorKind::NotFound => Ok(Self::default()),
            Err(error) => Err(format!("cannot read {}: {error}", path.display())),
        }
    }

    pub fn save_theme(theme: &Theme) -> Result<(), String> {
        let path =
            config_path().ok_or_else(|| "cannot find a home or XDG config directory".to_owned())?;
        let contents = match fs::read_to_string(&path) {
            Ok(contents) => contents,
            Err(error) if error.kind() == std::io::ErrorKind::NotFound => String::new(),
            Err(error) => return Err(format!("cannot read {}: {error}", path.display())),
        };
        let updated = update_theme(&contents, theme);

        if let Some(parent) = path.parent() {
            fs::create_dir_all(parent)
                .map_err(|error| format!("cannot create {}: {error}", parent.display()))?;
        }
        fs::write(&path, updated)
            .map_err(|error| format!("cannot write {}: {error}", path.display()))
    }

    fn parse(contents: &str) -> Result<Self, String> {
        let mut config = Self::default();

        for (index, line) in contents.lines().enumerate() {
            let line = strip_comment(line).trim();
            if line.is_empty() {
                continue;
            }

            let (key, value) = line
                .split_once('=')
                .ok_or_else(|| format!("line {}: expected `key = value`", index + 1))?;
            let key = key.trim();
            let value = parse_value(value, index + 1)?;

            match key {
                "font_family" if !value.is_empty() && !value.chars().any(char::is_control) => {
                    config.font_family = value.to_owned()
                }
                "font_family" => {
                    return Err(format!(
                        "line {}: font_family cannot be empty or contain control characters",
                        index + 1
                    ))
                }
                "font_size" => {
                    let size: f64 = value
                        .parse()
                        .map_err(|_| format!("line {}: font_size must be a number", index + 1))?;
                    if !(6.0..=48.0).contains(&size) {
                        return Err(format!(
                            "line {}: font_size must be between 6 and 48",
                            index + 1
                        ));
                    }
                    config.font_size = size;
                }
                "scrollback_lines" => {
                    let lines: i64 = value.parse().map_err(|_| {
                        format!("line {}: scrollback_lines must be an integer", index + 1)
                    })?;
                    if !(100..=1_000_000).contains(&lines) {
                        return Err(format!(
                            "line {}: scrollback_lines must be between 100 and 1000000",
                            index + 1
                        ));
                    }
                    config.scrollback_lines = lines;
                }
                "theme" => {
                    config.theme = match value {
                        "dark" => Theme::Dark,
                        "light" => Theme::Light,
                        _ => {
                            return Err(format!(
                                "line {}: theme must be `dark` or `light`",
                                index + 1
                            ))
                        }
                    }
                }
                _ => return Err(format!("line {}: unknown setting `{key}`", index + 1)),
            }
        }

        Ok(config)
    }
}

fn update_theme(contents: &str, theme: &Theme) -> String {
    let theme_setting = format!("theme = {}", theme.as_config_value());
    let mut updated = String::new();
    let mut found_theme = false;

    for line in contents.lines() {
        let is_theme_setting = strip_comment(line)
            .split_once('=')
            .is_some_and(|(key, _)| key.trim() == "theme");
        if is_theme_setting {
            updated.push_str(&theme_setting);
            found_theme = true;
        } else {
            updated.push_str(line);
        }
        updated.push('\n');
    }

    if !found_theme {
        updated.push_str(&theme_setting);
        updated.push('\n');
    }

    updated
}

fn strip_comment(line: &str) -> &str {
    let mut quoted = false;
    let mut escaped = false;

    for (index, character) in line.char_indices() {
        if character == '"' && !escaped {
            quoted = !quoted;
        } else if character == '#' && !quoted {
            return &line[..index];
        }

        escaped = character == '\\' && !escaped;
        if character != '\\' {
            escaped = false;
        }
    }

    line
}

fn parse_value(value: &str, line: usize) -> Result<&str, String> {
    let value = value.trim();
    let starts_quoted = value.starts_with('"');
    let ends_quoted = value.ends_with('"');

    match (starts_quoted, ends_quoted) {
        (true, true) if value.len() >= 2 => Ok(&value[1..value.len() - 1]),
        (true, _) | (_, true) => Err(format!("line {line}: unterminated quoted value")),
        _ => Ok(value),
    }
}

fn config_path() -> Option<PathBuf> {
    if let Some(directory) = env::var_os("XDG_CONFIG_HOME").filter(|value| !value.is_empty()) {
        let directory = PathBuf::from(directory);
        if directory.is_absolute() {
            return Some(directory.join("archtermnal/config"));
        }
    }

    env::var_os("HOME")
        .filter(|home| !home.is_empty())
        .map(|home| PathBuf::from(home).join(".config/archtermnal/config"))
}

#[cfg(test)]
mod tests {
    use super::{update_theme, Config, Theme};

    #[test]
    fn parses_user_settings_and_comments() {
        let config = Config::parse(
            r#"
                # Comfortable defaults for a large display
                font_family = "JetBrains # Mono"
                font_size = 14
                scrollback_lines = 50000
                theme = light # either dark or light
            "#,
        )
        .expect("valid configuration");

        assert_eq!(
            config,
            Config {
                font_family: "JetBrains # Mono".to_owned(),
                font_size: 14.0,
                scrollback_lines: 50_000,
                theme: Theme::Light,
            }
        );
    }

    #[test]
    fn rejects_values_outside_supported_limits() {
        let error = Config::parse("font_size = 99").expect_err("font size should be rejected");
        assert!(error.contains("between 6 and 48"));
    }

    #[test]
    fn rejects_unknown_settings_instead_of_silently_ignoring_typos() {
        let error = Config::parse("font_szie = 12").expect_err("typo should be reported");
        assert!(error.contains("unknown setting"));
    }

    #[test]
    fn rejects_unterminated_quoted_values() {
        let error = Config::parse("font_family = \"JetBrains Mono")
            .expect_err("unterminated quotes should be rejected");
        assert!(error.contains("unterminated quoted value"));
    }

    #[test]
    fn rejects_control_characters_in_font_family() {
        let error = Config::parse("font_family = \"Mono\tFont\"")
            .expect_err("control characters should be rejected");
        assert!(error.contains("control characters"));
    }

    #[test]
    fn updates_theme_without_discarding_other_settings() {
        let updated = update_theme(
            "font_size = 12\n# keep this comment\ntheme = dark # old theme\n",
            &Theme::Light,
        );

        assert!(updated.contains("font_size = 12"));
        assert!(updated.contains("# keep this comment"));
        assert!(updated.contains("theme = light"));
        assert!(!updated.contains("theme = dark"));
    }

    #[test]
    fn adds_theme_when_config_does_not_have_one() {
        assert_eq!(
            update_theme("font_size = 12\n", &Theme::Dark),
            "font_size = 12\ntheme = dark\n"
        );
    }
}
