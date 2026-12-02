## Before packaging, count what you're handing over

Run `cargo build --release` on the target system, and Cargo puts the release executable in `target/release/`. A **release build** is the finished product players download. It usually comes with the images, maps, and licenses the game uses. When you check it, gather everything in one clean folder first.

This time “Capybara's Hot Spring Trail” ships with the executable, `assets/hero.png`, `assets/hot-spring.map`, `licenses/OFL.txt`, and `README.txt`. Lesson 71's font is already inside the executable, but you still ship the original copyright and license text. If you switch to loading the font file at run time, the font file itself goes on the list too. The player's own save stays in the data folder picked in lesson 70.

> ⚠️ Intuition trap
>
> If the game starts in your development folder, it may just be reading an image or a level that happens to be sitting there. Unpack the release into an empty folder and launch it from another working directory. That's the easiest way to catch missing files and relative-path problems.

---

## Three ways to ship the same game

**Signing** lets the system check which publisher signed a file, and whether its contents changed after signing. **Notarization** is a step in the macOS release process: Apple receives the signed product and runs checks on it. Compressing just puts files into one package.

| System | Preparing the real release |
| --- | --- |
| Linux | You can prepare an AppDir (a folder holding the program, assets, and a launch entry), then make an AppImage with `appimagetool`. Or choose Flatpak, which declares the runtime and permissions the game needs, and build a single-file test bundle from a Flatpak repository. |
| macOS | Arrange the executable and assets into a `.app`. To release outside the Mac App Store, get an Apple Developer ID Application certificate, sign with `codesign`, and submit with `notarytool` for notarization. After you get an approval, follow Apple's steps to prepare the download. |
| Windows | Arrange the `.exe` and assets into a folder that can be unzipped, or make an installer too. Real signing needs a code-signing certificate that Windows trusts. Use `signtool` from the Windows SDK to sign and verify the executable or installer you ship. |

[AppImage tools](https://docs.appimage.org/introduction/software-overview.html) · [Flatpak single-file bundles](https://docs.flatpak.org/en/latest/single-file-bundles.html) · [Apple signing and notarization](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution) · [Microsoft SignTool](https://learn.microsoft.com/en-us/windows/win32/seccrypto/signtool)

---

## Check it on a clean system

Pick a machine that matches the target system and **processor architecture**. The architecture is the kind of instructions the processor uses, such as x86_64 or arm64. Put the system, architecture, and game version in the file name, like `hot-spring-0.1.0-linux-x86_64.AppImage`. Packaging tools and the folder layouts each system expects differ, so the table's steps start from that platform's release executable.

With no certificates yet, make an archive for internal testing and check the basics in an environment that allows test programs. If the operating system blocks the launch, write down the blocking message and the platform in your results. Once signing or notarization is done, check the real package again. The test environment can be a computer without Rust installed, or a clean virtual machine, which is another operating system running inside your computer.

1. Unpack or install the release, start the game, and confirm Capybara, the map, and the Traditional Chinese text are all readable.
2. Activate the right-hand flag and save. Close the game and open it again, then confirm the progress is still there.
3. Record the operating system, architecture, game version, and downloaded file name. For a Flatpak test bundle, also confirm the runtime it needs is available.

---

## Let testers pick their version from the file name

Give internal test archives a version, system, and architecture in the name too. Hand those three parts to `format!`, and switching targets only means switching data. Press **Ctrl+R** to compare the two releases.

```rust
fn main() {
    let version = "0.1.0";
    let targets = [("macos", "arm64"), ("windows", "x86_64")];
    for (system, arch) in targets {
        let file = format!("hot-spring-{version}-{system}-{arch}.tar.gz");
        println!("{file}");
    }
}
```

---

## Try it yourself

In this exercise, `test_archive` returns the file name of an internal test archive in the format `hot-spring-VERSION-SYSTEM-ARCH.tar.gz`. The three system tags are `linux`, `macos`, and `windows`. The test gives the architecture and version directly.

`missing_files` checks the folder list from before compression. It checks the platform's executable first (`capybara_game.exe` on Windows, `capybara_game` elsewhere), then `assets/hero.png`, `assets/hot-spring.map`, `licenses/OFL.txt`, and `README.txt` in that order. Return the missing items, in checking order. Press **Ctrl+R** to check.

```exercise
#[derive(Clone, Copy)]
enum Target { Linux, Mac, Windows }

fn test_archive(target: Target, version: &str, arch: &str) -> String {
    todo!()
}

fn missing_files(target: Target, files: &[&str]) -> Vec<&'static str> {
    todo!()
}
```

```check
fn main() {
    use Target::*;
    assert_eq!(test_archive(Linux, "0.1.0", "x86_64"), "hot-spring-0.1.0-linux-x86_64.tar.gz");
    assert_eq!(test_archive(Mac, "0.2.0", "arm64"), "hot-spring-0.2.0-macos-arm64.tar.gz");
    assert_eq!(test_archive(Windows, "0.1.0", "x86_64"), "hot-spring-0.1.0-windows-x86_64.tar.gz");
    let complete = ["README.txt", "capybara_game", "assets/hero.png",
                    "assets/hot-spring.map", "licenses/OFL.txt"];
    assert!(missing_files(Linux, &complete).is_empty());
    assert!(missing_files(Mac, &complete).is_empty());
    assert_eq!(missing_files(Windows, &complete), vec!["capybara_game.exe"]);
    assert_eq!(missing_files(Windows, &["capybara_game.exe", "README.txt"]),
               vec!["assets/hero.png", "assets/hot-spring.map", "licenses/OFL.txt"]);
    assert_eq!(missing_files(Mac, &complete[1..]), vec!["README.txt"]);
}
```

```solution
#[derive(Clone, Copy)]
enum Target { Linux, Mac, Windows }

fn test_archive(target: Target, version: &str, arch: &str) -> String {
    let os = match target {
        Target::Linux => "linux",
        Target::Mac => "macos",
        Target::Windows => "windows",
    };
    format!("hot-spring-{version}-{os}-{arch}.tar.gz")
}

fn missing_files(target: Target, files: &[&str]) -> Vec<&'static str> {
    let program = match target {
        Target::Windows => "capybara_game.exe",
        _ => "capybara_game",
    };
    [program, "assets/hero.png", "assets/hot-spring.map", "licenses/OFL.txt", "README.txt"]
        .into_iter()
        .filter(|path| !files.contains(path))
        .collect()
}
```
