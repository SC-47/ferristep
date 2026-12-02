## Pick a font you can ship with the game

A **font** is a set of text styles, and a **glyph** is the picture of one character in that font. The character “龜” (turtle) saved in dialogue is just data. The font decides what it looks like on screen. Your game might show Chinese text, such as Capybara's dialogue, the weapon name “橘之鏢” (Orange Dart), and “重生倒數：3 秒！” (“Revive countdown: 3 seconds!”). Any game that shows non-Latin text like this needs a font that includes those characters, and it should travel with the game.

First list the characters your game really shows, including digits and full-width punctuation. For development, you can use the Regular weight of Noto Sans CJK TC. This font uses the SIL Open Font License 1.1, which allows shipping it with a game. It also requires you to keep the copyright notice and the license text. Keep the original text that comes with the download in `OFL.txt` and ship it along.

> ⚠️ Intuition trap
>
> Being able to draw “HP 10” only proves that Latin letters and digits work. If Chinese text shows up as boxes, blanks, or substitute glyphs, the font may not include those characters. If the whole font fails to load, check the file and its format first.

[Download the Traditional Chinese (Taiwan) version](https://github.com/notofonts/noto-cjk/tree/main/Sans#downloading-noto-sans-cjk) · [Original font license](https://github.com/notofonts/noto-cjk/blob/main/Sans/LICENSE)

---

## Put the font inside the game program

Try this code in your own macroquad project. Put the downloaded `NotoSansCJKtc-Regular.otf` in `assets/fonts/` at the project root, and put the license at `licenses/OFL.txt`. If you experiment in lesson 69's project, keep a copy of the original `main.rs` first.

`include_bytes!` brings the contents of a file into the program at compile time. The path is measured from the source file that contains the macro, so from `src/main.rs` you need `../` to get back to the project root. That way the font travels with the game even if the player launches it from another working directory. A missing file is a compile error. A file that exists but can't be read as a font returns an error when it's loaded.

```text
use macroquad::prelude::*;

#[macroquad::main("Capybara Font Check")]
async fn main() {
    let bytes = include_bytes!("../assets/fonts/NotoSansCJKtc-Regular.otf");
    let font = load_ttf_font_from_bytes(bytes);
    if let Err(error) = &font {
        eprintln!("Font failed to load: {error:?}");
    }

    loop {
        clear_background(SKYBLUE);
        match &font {
            Ok(font) => {
                // "Capybara picks up the Orange Dart!"
                draw_text_ex("卡比巴拉拿起橘之鏢！", 20.0, 42.0, TextParams {
                    font: Some(font),
                    font_size: 24,
                    color: BLACK,
                    ..Default::default()
                });
                // "Hot-spring flag activated. Revive countdown: 3 seconds!"
                draw_text_ex("溫泉旗已啟用。重生倒數：3 秒！", 20.0, 76.0, TextParams {
                    font: Some(font),
                    font_size: 24,
                    color: BLACK,
                    ..Default::default()
                });
            }
            Err(_) => {
                draw_text("Could not load game font.", 20.0, 42.0, 24.0, MAROON);
            }
        }
        next_frame().await;
    }
}
```

`load_ttf_font_from_bytes` hands the file contents to macroquad to load. Each time you draw Chinese text with `draw_text_ex`, pass the loaded font and size through `TextParams`. If loading fails, the game draws a short English message with the built-in font and writes the detailed error to the terminal.

Try real dialogue on Linux, macOS, and Windows. Shrink the window to the smallest size the game allows, and check that the text doesn't get squeezed together and that line endings and punctuation aren't cut off. Lesson 66's small images can keep scaling up by whole-number multiples. Dialogue can be drawn straight onto the window after scaling, so the text stays large enough.

[macroquad font loading function](https://docs.rs/macroquad/0.4.16/macroquad/text/fn.load_ttf_font_from_bytes.html)

---

## List the characters the game actually uses

`chars()` takes out one character at a time. A `BTreeSet` is a set that keeps its values sorted and drops duplicates. Put two lines you need to check into it, then press **Ctrl+R** to see which characters need checking. Keep digits and punctuation, and skip whitespace.

```rust
use std::collections::BTreeSet;

fn main() {
    // "1 Orange Dart" and "Revive countdown: 3 seconds!"
    let lines = ["橘之鏢 1 把", "重生倒數：3 秒！"];
    let mut needed = BTreeSet::new();
    for line in lines {
        for ch in line.chars() {
            if !ch.is_whitespace() {
                needed.insert(ch);
            }
        }
    }
    println!("Characters to check: {needed:?}");
}
```

---

## Try it yourself

`font_ready` checks whether the build list has both the given font and the license file. The file names must match exactly. The list can also hold other files.

`missing_chars` receives one line used in the game and a **pretend** glyph list. It returns the characters in the sentence that are missing, in the order they first appear, with each one only once. You can skip whitespace with `is_whitespace()`. This exercise practices matching against a list. A real font still has to be checked on the game screen. Press **Ctrl+R** to check.

```exercise
fn font_ready(files: &[&str]) -> bool {
    todo!()
}

fn missing_chars(text: &str, covered: &[char]) -> Vec<char> {
    todo!()
}
```

```check
fn main() {
    let font = "assets/fonts/NotoSansCJKtc-Regular.otf";
    let license = "licenses/OFL.txt";
    assert!(font_ready(&[license, "assets/hero.png", font]));
    assert!(!font_ready(&[font]));
    assert!(!font_ready(&[license]));
    assert!(!font_ready(&[font, "licenses/OFL.txt.bak"]));
    assert_eq!(missing_chars("橘之鏢 3！橘橘\n", &['之', '鏢', '3']), vec!['橘', '！']);
    assert_eq!(missing_chars("旗\t 1", &['旗', '1']), Vec::<char>::new());
    assert_eq!(missing_chars("光、磁、光", &[]), vec!['光', '、', '磁']);
}
```

```solution
fn font_ready(files: &[&str]) -> bool {
    files.contains(&"assets/fonts/NotoSansCJKtc-Regular.otf")
        && files.contains(&"licenses/OFL.txt")
}

fn missing_chars(text: &str, covered: &[char]) -> Vec<char> {
    let mut missing = Vec::new();
    for ch in text.chars() {
        if !ch.is_whitespace() && !covered.contains(&ch) && !missing.contains(&ch) {
            missing.push(ch);
        }
    }
    missing
}
```
