## Chain the queued hints together

When Capybara steps into the hot spring, the game shows "Pick an orange," "Hang the towel," and "Enter the spring," one after another. The recap screen wants to start playing from the most recent one. First, see how the hints get linked together in the program.

Each stop is called a **node**, and it stores this stop's value plus the next stop. The whole chain is a **linked list**. As long as you have the first stop, you can follow `next` all the way along. Use lesson 16's `Option` to say there might be a next stop, with `None` meaning you've reached the end. The first stop uses the same type, so the whole chain can be empty.

`Box::new(value)` puts the value on the heap you met in lesson 08, and gives back a handle that owns it. The handle itself has a fixed size, and handing off the handle also hands off the value inside. If a `ListNode` directly contained another `ListNode`, Rust couldn't work out how much space one node needs. With `next: Option<Box<ListNode>>`, each stop only has to leave room for the next stop's handle, or for an empty value.

The step that moves ownership around the most is `node.next.take()`. It hands over the field's old value, and that slot becomes `None` at the same time. The whole chain that used to hang off `node` now belongs to the variable that catches the returned value.

> ⚠️ Intuition trap
>
> After you call `take()`, you can no longer reach the old next stop from `node.next`. To keep the rest of the chain, catch it in a variable first. Making just the last node the new first stop doesn't reconnect the other nodes either. You have to relink every `next` one at a time.

---

## Reverse one stop at a time

[LeetCode 206 · Reverse Linked List](https://leetcode.com/problems/reverse-linked-list/) gives you a chain of nodes linked in one direction, and you hand back the first stop after reversing it. Number the hints 1, 2, and 3 for now. Your hands hold two chains, `remaining` (not yet handled) and `reversed` (already reversed). Each round, detach the first stop of the unhandled chain and attach it in front of the reversed chain.

| Detached | Rest taken out | reversed after linking |
| --- | --- | --- |
| 1 | 2 → 3 | 1 |
| 2 | 3 | 2 → 1 |
| 3 | Empty | 3 → 2 → 1 |

`while let Some(mut node) = remaining` takes over the first stop whenever there is one, and inside the loop `remaining` takes over the rest of the chain. At the end of each round, `reversed` owns the first stop you just linked.

```rust
struct ListNode {
    value: i32,
    next: Option<Box<ListNode>>,
}

fn reverse_list(mut remaining: Option<Box<ListNode>>) -> Option<Box<ListNode>> {
    let mut reversed = None;
    while let Some(mut node) = remaining {
        remaining = node.next.take();
        node.next = reversed;
        reversed = Some(node);
    }
    reversed
}

fn main() {
    let last = Box::new(ListNode { value: 3, next: None });
    let middle = Box::new(ListNode { value: 2, next: Some(last) });
    let first = Box::new(ListNode { value: 1, next: Some(middle) });
    let mut reversed = reverse_list(Some(first));
    let mut playback = Vec::new();
    while let Some(node) = reversed {
        playback.push(node.value);
        reversed = node.next;
    }
    assert_eq!(playback, vec![3, 2, 1]);
    println!("{playback:?}");
}
```

With `n` stops, you detach and relink `n` times, so the time is `O(n)`. All the original nodes are kept, and you only hold a fixed number of handles at a time, so the extra space is `O(1)`.

---

## Try it yourself

Finish `reverse_list`, relinking the original nodes one at a time onto the reversed list. First use `take()` to hold on to the part you haven't handled yet, then change `next`. Press **Ctrl+R** to check the order and the length of an empty chain, a single node, and several nodes. Hints with the same number must all be kept.

```exercise
struct ListNode {
    value: i32,
    next: Option<Box<ListNode>>,
}

fn reverse_list(mut remaining: Option<Box<ListNode>>) -> Option<Box<ListNode>> {
    todo!()
}
```

```check
fn verify(values: &[i32], expected: &[i32]) {
    let mut head = None;
    let mut addresses = Vec::new();
    for &value in values.iter().rev() {
        let node = Box::new(ListNode { value, next: head });
        addresses.push(&*node as *const ListNode);
        head = Some(node);
    }
    let mut actual = reverse_list(head);
    for (&value, &address) in expected.iter().zip(&addresses) {
        let node = actual.expect("a node is missing");
        assert_eq!(node.value, value);
        assert_eq!(&*node as *const ListNode, address);
        actual = node.next;
    }
    assert_eq!(actual.is_none(), true);
}

fn main() {
    verify(&[], &[]);
    verify(&[9], &[9]);
    verify(&[2, 5, 2, 3], &[3, 2, 5, 2]);
}
```

```solution
struct ListNode {
    value: i32,
    next: Option<Box<ListNode>>,
}

fn reverse_list(mut remaining: Option<Box<ListNode>>) -> Option<Box<ListNode>> {
    let mut reversed = None;
    while let Some(mut node) = remaining {
        remaining = node.next.take();
        node.next = reversed;
        reversed = Some(node);
    }
    reversed
}
```

[LeetCode 21 · Merge Two Sorted Lists](https://leetcode.com/problems/merge-two-sorted-lists/) asks you to link two sorted chains of nodes into one. Start by comparing the first stop of each chain. [LeetCode 23 · Merge k Sorted Lists](https://leetcode.com/problems/merge-k-sorted-lists/) stretches the same job to many chains. Once you've learned in lesson 32 how to take out the smallest value first, think about how to make fewer comparisons.
