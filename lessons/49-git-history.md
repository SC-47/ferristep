## 存了檔，還要記下一次改動

上課把玩家的進度寫進檔案。開發者也需要回查程式的舊版本。Git 把一組檔案的狀態記成一次 **commit**。每次記錄附上一句摘要，讓後來的人查得到當時為何修改。

在自己建立的 Cargo 專案資料夾執行 `git status`，可查看目前的變動。若專案還沒用 Git 管理，先在該資料夾執行一次 `git init`。第一次提交若要求姓名和信箱，可以在自己的專案設定 `git config user.name "你的名字"` 和 `git config user.email "你的信箱"`。

| 程式檔案的三份狀態 | 怎麼看？ |
| --- | --- |
| 目前磁碟上的檔案 | 用編輯器打開，或用 `git status` 看哪些檔案改了 |
| 已選入下次提交的內容，叫暫存區 | 用 `git diff --staged` 看它和上次提交的差異 |
| 已提交的版本 | 用 `git log --oneline` 找紀錄；用 `git show` 看最近一次提交的差異 |

`git diff` 比較磁碟上的內容與暫存區，列出已受 Git 管理、尚未選入暫存區的差異。新檔還沒加進 Git 時，先從 `git status` 找到它，再打開讀內容。 [Git 的差異指令](https://git-scm.com/docs/git-diff)

---

## 讀一次復活修正的差異

第 47 課改過扣血。這次測試先確認一件配套規則：角色要倒下才補滿血。差異中以 `-` 開頭的程式行是移除的舊內容，以 `+` 開頭的是加進去的內容。開頭的符號屬於差異，程式裡沒有這些符號。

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

此處的 `@@` 行標出前後版本的行號與行數。順著 `revive` 看一次：倒下時是 0，現在仍補到 5；活著時是 3，現在會保留 3。兩個案例都應該跑。順手改的開場文字可以留給另一次提交。

---

## 選進暫存區，再提交

假設專案已有下方的角色檔案與測試檔案。先執行 `git status`、`git diff`，讀過規則和測試後，執行 `cargo test`。接著選入這兩個檔案，讀一次準備提交的差異，確認測試過的版本都已選入。

```text
git add src/player.rs tests/revival.rs
git diff --staged
git commit -m "fix: keep health when a living player revives"
git show
```

若是專案第一次提交，先將執行所需的初始設定和程式記成一版，再做上面的修正。日後回查這次提交時，摘要會說明目的，差異會留下規則與對應的測試。

> ⚠️ 直覺陷阱
>
> 編輯器的存檔只改磁碟上的檔案。`git add` 選入的是當下的內容，選入後再編輯同一檔，新的變動仍要再選一次。用兩種 `diff` 都查一遍，就找得到各自在哪裡。

---

## 自己試試

下面是工作到一半的紀錄。用表格追一次：哪些內容會進下一次提交？要讓復活修正與測試同一次提交，還缺哪一步？先在心裡或紙上寫出答案，再往下翻到測驗核對。

| 時間 | 動作 |
| --- | --- |
| 1 | 改 `src/player.rs`，讓活著的角色保留血量 |
| 2 | 執行 `git add src/player.rs` |
| 3 | 改 `tests/revival.rs`，加上活著時保留血量的案例 |
| 4 | 改 `src/main.rs` 的開場標題 |
| 5 | 執行 `cargo test`，全部通過 |

再想一次：若第 5 步前又修了 `player.rs` 一行，哪個指令看得到這一行？要讓提交記下測過的內容，還要選入哪些檔案？

現在把同一個選擇寫成小練習。依序查看傳進來的變動檔案名稱，只把 `src/player.rs` 和 `tests/revival.rs` 中有出現的項目加進回傳清單。保留傳入的順序。`'static` 在這裡表示檔名由程式裡的字串常值提供，先保留原樣。程式只核對選擇，按 **Ctrl+R** 核對。實際的 `git add` 仍由你在自己的專案執行。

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
