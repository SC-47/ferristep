## Keep the question and the evidence together in a notebook

A Jupyter **notebook** puts text, code, and output in one file. Each section is called a **cell**. A text cell records the question: “After switching to version 0.2, do people still die near the Orange Bridge?” Code cells read the records, clean them, and compute the hotspots, and at the end a text cell notes what you saw.

The background worker that runs the code is called the **kernel**. evcxr provides a kernel that can run Rust in Jupyter. It keeps the variables made by earlier cells, so later cells can use earlier results.

> ⚠️ Intuition trap
>
> After you edit a data cell, old output still shows the old numbers. Only when you rerun the cells that depend on the old data does the output update. Before handing it over, run everything from an empty state to confirm the order saved in the file is enough.

---

## Install the kernel and run it again

Install Notebook following the [Jupyter installation guide](https://jupyter.org/install), and make sure the terminal can find `jupyter`. If you manage Rust with rustup, run the commands below in the terminal in order. The first line installs the Rust standard library source, and the last two install evcxr's Jupyter kernel and then let Jupyter recognize it.

```text
rustup component add rust-src
cargo install --locked evcxr_jupyter
evcxr_jupyter --install
```

In the folder that holds your notebook and test data, run `jupyter notebook`, and open a new Rust notebook in the browser. If Rust doesn't appear in the list, use `jupyter kernelspec list` to check whether it's registered in the Jupyter environment you're using, then see the [evcxr installation guide](https://github.com/evcxr/evcxr/blob/main/evcxr_jupyter/README.md).

---

## See how old output sticks around

Start with a text cell that states the question and the version you used. Then add two code cells. In cell 1, enter `let deaths = [1, 4, 2, 0];`. In cell 2, enter `println!("{}", deaths.iter().sum::<i32>());`. Press **Shift+Enter** to run each cell, and cell 2 prints 7.

Change cell 1 to `let deaths = [1, 2, 2, 0];` and run it. Look at the 7 under cell 2, then run cell 2 to check the new total, 5. Choose Restart Kernel and Run All Cells from the menu, and you should get 5 as well. If cell 2 runs before cell 1, the clean kernel doesn't have `deaths` yet, and you'll get an error.

In Ferris Step you can also press **Ctrl+R** first to see a single-file version with the same order.

```rust
fn main() {
    let deaths = [1, 2, 2, 0];
    let total = deaths.iter().sum::<i32>();
    println!("Total deaths {total}");
}
```

Swap these two cells for the samples from earlier lessons, and in order put in the counts from loading and cleaning, the heatmap, the same-version group comparison, and your observations. Keep the data file's relative path and the version. Move the calculations you use often back into functions in a Cargo project, and use `cargo test` to check empty data and hand-calculated results. In the notebook, check the output against the same sample, and keep the steps for restarting and running everything.

---

## Try it yourself

The starter code provides three steps. `read` gets numbers from a small CSV, `clean` skips missing values and keeps the first complete record for each ID, and `report` hands back the number of complete records and the total deaths. Finish `analyze` by chaining the three steps into one call, redoing everything from the raw text passed in each time. Press **Ctrl+R** to check.

```exercise
use std::collections::HashSet;

fn read(input: &str) -> Vec<(u32, Option<u32>)> {
    input.lines().skip(1).map(|line| {
        let (id, deaths) = line.split_once(',').unwrap();
        (id.parse().unwrap(), deaths.parse().ok())
    }).collect()
}

fn clean(rows: Vec<(u32, Option<u32>)>) -> Vec<u32> {
    let mut seen = HashSet::new();
    rows.into_iter().filter_map(|(id, deaths)| {
        let deaths = deaths?;
        if seen.insert(id) { Some(deaths) } else { None }
    }).collect()
}

fn report(deaths: &[u32]) -> (usize, u32) {
    (deaths.len(), deaths.iter().sum())
}

fn analyze(input: &str) -> (usize, u32) {
    todo!()
}
```

```check
fn main() {
    let bath = "id,deaths\n1,\n2,0\n1,3\n1,8";
    let grove = "id,deaths\n1,7\n3,2";
    assert_eq!(analyze(bath), (2, 3));
    assert_eq!(analyze(grove), (2, 9));
    assert_eq!(analyze("id,deaths"), (0, 0));
    assert_eq!(analyze(bath), (2, 3));
}
```

```solution
use std::collections::HashSet;

fn read(input: &str) -> Vec<(u32, Option<u32>)> {
    input.lines().skip(1).map(|line| {
        let (id, deaths) = line.split_once(',').unwrap();
        (id.parse().unwrap(), deaths.parse().ok())
    }).collect()
}

fn clean(rows: Vec<(u32, Option<u32>)>) -> Vec<u32> {
    let mut seen = HashSet::new();
    rows.into_iter().filter_map(|(id, deaths)| {
        let deaths = deaths?;
        if seen.insert(id) { Some(deaths) } else { None }
    }).collect()
}

fn report(deaths: &[u32]) -> (usize, u32) {
    (deaths.len(), deaths.iter().sum())
}

fn analyze(input: &str) -> (usize, u32) {
    let rows = read(input);
    let deaths = clean(rows);
    report(&deaths)
}
```
