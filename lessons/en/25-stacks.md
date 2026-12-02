## Close the most recently opened marker first

Your side-scrolling game has to show Capybara's dialogue. When editing a line, you use brackets as formatting markers, for example `(Come soak in the [toasty] spring!)`. Parentheses mark the whole line, and square brackets mark the text inside it that gets emphasis. **Nested** means one pair of markers sits completely inside another. You have to close the inner square bracket before you can close the outer parenthesis.

Put each opening bracket that's waiting for a partner onto the end of a `Vec`, and only ever take out the one you put in last. This way of organizing data is called a **stack**, and its order of use is called **last in, first out**. It shares a name with lesson 08's memory area, but this lesson uses the word for the rules about how data goes in and out. Use `push` to add to the end, and `pop()` to take from the end. When the stack is empty, you get `None`.

> ⚠️ Intuition trap
>
> `([)]` has two openers and two closers, yet it goes wrong when it reaches the `)`. The most recently opened bracket is `[`, so the next closer has to be `]`. If you took out the oldest first instead, you'd pull out the expected `)` first and wrongly treat this crossed-over line as valid.

---

## Check every time you see a closing bracket

[LeetCode 20 · Valid Parentheses](https://leetcode.com/problems/valid-parentheses/) limits the input to three kinds of brackets, and asks whether the whole string pairs up by kind and by the order of opening and closing. The game version also has to deal with dialogue text, so it skips any character that isn't a bracket. In the code below, when it meets an opening bracket, it pushes the **closing bracket it expects** onto the stack. When it meets a closing bracket, it pops one from the end and confirms the two are the same.

Walk through `([{}])` once. In the table, the end of the stack is on the right.

| Read | Action | Still waiting for |
| --- | --- | --- |
| `(` | Push `)` | `)` |
| `[` | Push `]` | `)]` |
| `{` | Push `}` | `)]}` |
| `}` | Pop `}`, it matches | `)]` |
| `]` | Pop `]`, it matches | `)` |
| `)` | Pop `)`, it matches | Empty |

In a `match`, use `|` to put the three closing brackets on one branch. A list's `is_empty()` returns `true` when it's empty, which you can use to catch markers that are still unclosed after reading everything.

```rust
fn tags_match(dialogue: &str) -> bool {
    let mut pending = Vec::new();
    for ch in dialogue.chars() {
        match ch {
            '(' => pending.push(')'),
            '[' => pending.push(']'),
            '{' => pending.push('}'),
            ')' | ']' | '}' => {
                if pending.pop() != Some(ch) {
                    return false;
                }
            }
            _ => {}
        }
    }
    pending.is_empty()
}

fn main() {
    assert_eq!(tags_match("(Come soak in the [toasty] spring!)"), true);
    assert_eq!(tags_match("([)]"), false);
    println!("{}", tags_match("([{}])"));
}
```

The time is `O(n)`, since each character is handled at most once. The stack holds at most as many brackets as are open at the same time, which can come close to `n`, so the worst-case extra space is `O(n)`.

---

## Try it yourself

Finish `tags_match`. A line of dialogue can use all three kinds of brackets, and every other character is skipped. When pairing, check the kind, and after reading everything, check that the stack is empty. Press **Ctrl+R** to check nesting, crossed-over brackets, a missing opener or closer, and dialogue with no markers.

```exercise
fn tags_match(dialogue: &str) -> bool {
    todo!()
}
```

```check
fn main() {
    assert_eq!(tags_match(""), true);
    assert_eq!(tags_match("Capybara loves a soak"), true);
    assert_eq!(tags_match("(Come soak [toasty {together}] in the spring!)"), true);
    assert_eq!(tags_match("[]{}()"), true);
    assert_eq!(tags_match("([)]"), false);
    assert_eq!(tags_match("([}])"), false);
    assert_eq!(tags_match("wait]"), false);
    assert_eq!(tags_match("(wait wait"), false);
}
```

```solution
fn tags_match(dialogue: &str) -> bool {
    let mut pending = Vec::new();
    for ch in dialogue.chars() {
        match ch {
            '(' => pending.push(')'),
            '[' => pending.push(']'),
            '{' => pending.push('}'),
            ')' | ']' | '}' => {
                if pending.pop() != Some(ch) {
                    return false;
                }
            }
            _ => {}
        }
    }
    pending.is_empty()
}
```

[LeetCode 150 · Evaluate Reverse Polish Notation](https://leetcode.com/problems/evaluate-reverse-polish-notation/) puts the operator after the two numbers, for example `8 3 -`. When you see an operator, pop the 3 on the right and the 8 on the left, in that order. Read the numbers by converting text to integers, as in lesson 16. [LeetCode 155 · Min Stack](https://leetcode.com/problems/min-stack/) also needs the minimum at any moment. Think about it: when you push a value, could you record the minimum at that moment in the same slot?
