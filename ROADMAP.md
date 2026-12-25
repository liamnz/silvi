# silvi roadmap

A high-level view of where development is heading. It isn't a plan or a commitment, so change it whenever we like.

Each phase is built in thin slices, and every slice ends with a `silvi` command Liam can run. Commands that look inside a stage are kept, not thrown away. Each phase also has one number to hit.

0. **Before the compiler:** rough mock-ups of the CLI and report, which only set a direction. The real joy test is driving working prototypes on real data.
1. **Spike:** the kernel in Blood, timed against hand-written C, with the reference datasets and a benchmark harness set up. Threads, SIMD and WebAssembly are proven. Visible through small look-inside commands: how one column is sorted into buckets, a leaf's histogram, and the best split found, plus a `silvi bench` that prints the timings. These commands stay in the CLI for good. *Done when:* the kernel is within 1.2x of C and a silent trace costs nothing.
2. **Lovable core:** `silvi fit` and `predict` on CSV and Arrow IPC, with losses for normal, binary and categorical outcomes, early stopping and live terminal output. *Done when:* Higgs trains within 1.5x of LightGBM and a 20k-row fit takes under 1 s.
3. **White box:** the trace (saved as an Arrow table, with text and CSV export), the HTML report, contributions, `silvi explain`, following one observation through the trees, and `--watch`. Then the questions you can ask a model: why not, what if, rewind, turn one dial, show the sums and trace a mistake.
4. **All-in-one:** automatic preprocessing that can show one row's journey from raw file to model, Parquet and Vortex (including Parquet export of the trace), `silvi tune` with time budgets, where you can step through the search and guess its next move, and `--repeats` (fit several models and average them). *Done when:* a 10-minute tune matches hand-tuned LightGBM.
5. **Breadth:** forced splits, plug-ins (GOSS, DART, oblivious trees, linear leaves, distributional) and ranking.

## Reference datasets

A small set we use for demos, tests and speed comparisons, one per kind of problem:

- **California housing** (20k rows): a continuous outcome. The first demo.
- **Adult census income** (49k rows): estimating a probability, with mixed feature types and missing values.
- **French motor claims, freMTPL2** (680k rows): claim counts and amounts, for Poisson and Tweedie losses with exposure offsets.
- **Covertype** (581k rows): an outcome with 7 categories.
- **HIGGS** (11M rows): a binary outcome at scale. The speed benchmark against LightGBM and XGBoost.

## Later

- A Python interface, once the CLI and library have settled.
- Formal benchmark suites (such as TabArena) once the Python interface exists.

## Now

Phase 2 is under way. The look-inside commands, `bench`, `fit` and `predict` work on CSV, for outcomes that are a number or a yes or no, with early stopping. Still to come in this phase: Arrow IPC, outcomes with several categories and live terminal output.
