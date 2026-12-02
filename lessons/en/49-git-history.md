## Saving a file isn't enough: record each change too

The last lesson wrote the player's progress to a file. Developers also need to look back at old versions of their code. Git records the state of a set of files as a **commit**. Each record comes with a one-line summary, so whoever comes later can find out why a change was made.

In a Cargo project folder you created yourself, run `git status` to see the current changes. If the project isn't under Git yet, run `git init` once in that folder. If your first commit asks for a name and email, set them for your own project with `git config user.name "Your Name"` and `git config user.email "you@example.com"`.

| The three states of your code files | How to look at it |
| --- | --- |
| The files on disk right now | Open them in an editor, or use `git status` to see which files changed |
| What you've picked for the next commit, called the staging area | Use `git diff --staged` to see how it differs from the last commit |
| The committed version | Find records with `git log --oneline`; use `git show` to see the latest commit's diff |

`git diff` compares what's on disk with the staging area, and lists differences in files Git already tracks that haven't been staged. A new file Git hasn't seen yet won't appear there, so find it in `git status` first and then open it to read it. [Git's diff command](https://git-scm.com/docs/git-diff)

---

## Read the diff of a revive fix

Lesson 47 changed the HP subtraction. This time the test first confirms a matching rule: HP is only refilled when the character has fallen. In a diff, lines starting with `-` are old content that was removed, and lines starting with `+` are content that was added. Those leading symbols belong to the diff; they aren't in your code.

```text
--- a/src/player.rs
+++ b/src/player.rs
@@ -15,3 +15,5 @@
     pub fn revive(&mut self) {
-        self.hp = 5;
+        if self.hp == 0 {
+            self.hp = 5;
+        }
     }
```

The `@@` line marks the line numbers and line counts in the old and new versions. Follow `revive` through once. When fallen, HP is 0 and still gets refilled to 5. When alive with 3 HP, it now keeps the 3. Both cases should be run. A tweak to the opening text that you made along the way can wait for a separate commit.

---

## Stage it, then commit

Suppose your project already has the player file and test file below. Run `git status` and `git diff` first, read the rule and the test, then run `cargo test`. Next, stage these two files and read the diff you're about to commit, to confirm everything you tested has been staged.

```text
git add src/player.rs tests/revival.rs
git diff --staged
git commit -m "fix: keep health when a living player revives"
git show
```

If this is the project's first commit, first record the starting setup and code in one version, then make the fix above. When you look back at this commit later, the summary explains the purpose, and the diff keeps the rule and its matching test.

> ⚠️ Intuition trap
>
> Saving in your editor only changes the file on disk. `git add` stages the content as it is right now. If you edit the same file after staging it, the new changes still need staging again. Check with both kinds of `diff` and you'll find where each change is.

---

## Try it yourself

Below is a log of half-finished work. Trace it with the table: what goes into the next commit? What step is missing if you want the revive fix and its test in the same commit? Write your answer in your head or on paper first, then scroll down to the quiz to check it.

| Time | Action |
| --- | --- |
| 1 | Edit `src/player.rs` so a living character keeps its HP |
| 2 | Run `git add src/player.rs` |
| 3 | Edit `tests/revival.rs` to add a case for keeping HP while alive |
| 4 | Edit the opening title in `src/main.rs` |
| 5 | Run `cargo test`, and everything passes |

Think once more: if you fixed one more line in `player.rs` before step 5, which command shows that line? To make the commit record what you tested, which files do you still need to stage?

Now turn the same choice into a small exercise. Look through the changed file names passed in, and add only the ones that are `src/player.rs` or `tests/revival.rs` to the list you return. Keep the order they came in. `'static` here means the file names come from string literals in the program, so leave it as it is. The code only checks the selection, so press **Ctrl+R** to check. You still run the real `git add` in your own project.

```cargo exercise
// file: Cargo.toml
[package]
name = "capybara_game"
version = "0.1.0"
edition = "2021"
// file: src/lib.rs
pub fn revival_files(changed: &[&'static str]) -> Vec<&'static str> {
    todo!()
}
```

```cargo check
// file: tests/revival_files.rs
use capybara_game::revival_files;

#[test]
fn includes_both_rule_and_test_without_unrelated_changes() {
    let changed = ["tests/revival.rs", "src/main.rs", "src/player.rs"];
    assert_eq!(revival_files(&changed), vec!["tests/revival.rs", "src/player.rs"]);
}

#[test]
fn only_includes_changes_that_exist() {
    assert_eq!(revival_files(&["src/player.rs"]), vec!["src/player.rs"]);
    assert!(revival_files(&["src/main.rs"]).is_empty());
    assert!(revival_files(&[]).is_empty());
}
```

```cargo solution
// file: src/lib.rs
pub fn revival_files(changed: &[&'static str]) -> Vec<&'static str> {
    let mut selected = Vec::new();
    for &file in changed {
        if file == "src/player.rs" || file == "tests/revival.rs" {
            selected.push(file);
        }
    }
    selected
}
```
