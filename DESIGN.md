# silvi design

Where we're heading. Change this freely; the code is the source of truth.

## Architecture

silvi is a pipeline of functions over plain data. Data flows left to right, and each stage is a function that takes one plain, named thing and hands the next stage another. The stages are not objects: they keep no hidden state, and there are no class hierarchies. Everything a stage learns from the data ends up inside the model, so prediction can replay it exactly.

```
 file ──▶ Reader ──▶ Prep ──▶ Binner ──▶ Fitter  ──▶ Model ──▶ Predictor ──▶ file
          Table      Recipe   Bins       Ensemble    .silvi    predictions
                                           │
                               Loss · Sampler · Grower
                                           │
                                         Kernel

 Trace: every stage emits events ──▶ terminal, .silvitrace ──▶ Report
 Tuner: runs the pipeline many times with different settings
 CLI:   one thin command per library function
```

### Components

| Component | Its job | Takes | Gives |
| --- | --- | --- | --- |
| **Reader / Writer** | Turn files into columns and back. One per format | A file | A `Table`: named, typed columns with missing values kept as missing |
| **Prep** | Decide what each column is and make it usable by trees: expand dates, group rare categories, drop ID-like columns, split off held-out rows | A `Table` and the outcome's name | A `Recipe` (the fitted steps), plus the training and held-out rows |
| **Binner** | Sort each feature's values into at most 256 buckets, once | Prepared rows | `Bins` (the cut points) and the rows as compact bucket codes |
| **Fitter** | The training loop. Each round it asks the loss where the model is wrong, grows a tree to fix it, and checks the held-out rows | Bucket codes, the outcome, settings | An `Ensemble`: a starting value plus a list of trees |
| **Model** | The one thing you keep. Bundles the `Recipe`, the `Ensemble`, the loss and the settings that made it | | A `.silvi` file |
| **Predictor** | Replay the recipe on new rows, walk the trees, convert to the outcome's scale | A `Model` and a `Table` | Predictions, and on request each feature's contribution |
| **Trace** | The event stream every stage writes to. Handlers decide what happens to events | Events | Live terminal output, a `.silvitrace` file, or nothing |
| **Report** | Draw everything the trace and model know | A `Model` and its trace | One self-contained HTML file |
| **Tuner** | Search for good settings within a time budget | A search space, a budget, and the pipeline | A list of trials and the best settings |
| **CLI** | Parse arguments, call one library function, format the result | | |

### The swappable parts inside the Fitter

These three interfaces are the hackable surface. Each is a small set of questions the Fitter asks, and anything that can answer them can do the job. There is no base class to inherit from. Built-in ones use the same interfaces as yours would.

- **Loss** defines what "wrong" means. The Fitter asks it four things: what is a sensible starting prediction, what are each row's working residual and working weight given the current predictions, how do I convert a raw score to the outcome's scale (for example to a probability), and what is the loss on these rows. Each family of outcome (normal, binary, Poisson and the rest) is one small `Loss`.
- **Sampler** decides what each tree gets to see. Asked once per round: which rows, with what weights, and which features.
- **Grower** builds one tree. It is given the bucket codes, the working residuals and weights, and any constraints. It decides which leaf to split next and when to stop, and it emits a trace event for every split it considers. Leaf-wise, depth-wise and oblivious trees are three Growers.

Growers do no arithmetic of their own. They call the **Kernel**, which offers three operations: build a leaf's histogram (per feature and bucket, the total working weight and weighted working residual), find the best split in a histogram, and divide a leaf's rows in two. The Kernel is the only code that touches raw memory and the only place speed is won or lost, so it stays small and closed. Everything above it stays open.

### What passes between them

- **Table.** Columns as the user knows them. The only thing readers and writers need to agree on.
- **Recipe.** An ordered list of fitted preparation steps. Readable with `silvi inspect`.
- **Tree.** Splits are stored in the data's own units ("income < 5.03", "region is one of A, C"), not as bucket numbers. So prediction and reading a tree never need the bins.
- **Ensemble.** A starting value and the trees, each scaled by the step size.
- **Outcome.** The outcome's name, its family and, for a yes or no outcome, which value the probability is of. Decided once when the data is read, then carried by the model, the predictions and the looks.
- **Working.** What the Fitter keeps for each row while it fits: the outcome, the current score, the working residual and the working weight. Every family keeps the same four. A family that weighs every row equally has no weights at all, which is the one fast path.
- **Rows.** The rows to learn from and the rows held out. The Grower divides both as it splits, so a finished tree already knows which leaf every row is in.
- **Event.** A small record such as "data read", "column dropped", "split considered", "round finished" or "trial finished". The terminal output, the trace file and the report are all just views of events.
- **Trace file.** The events saved as an Arrow table, one row per event, so it opens in Python, R and other tools as ordinary data. It is written in batches as training runs (Arrow's streaming form, which needs no closing footer), so `--watch` can read it while it grows and a crashed run keeps everything written so far. By default it keeps only the best few runners-up for each split, with an option to record every candidate. A command prints a trace as readable text or exports it to CSV, and to Parquet once silvi can write Parquet.

### Where the code lives

The library is one flat namespace, `silvi`, with one file per stage. Read from the top and each file uses only the ones above it:

```
silvi/
  error  table  csv  read        a file becomes a Table
  family  outcome                what is being predicted, and its loss
  bins                           columns become bucket codes
  kernel                         histograms, best cut, dividing rows
  tree  split  working  grow     the Grower and what it is handed
  options  training  model  fit  the Fitter and the Model it makes
  predict                        the Predictor
  look/                          the look-inside commands: columns, bins, split, tree, bench
cli/                             one file per command, plus shared text helpers
```

Only the verbs, the data they take and return, and the parts meant to be swapped are `pub`. Everything else is `priv`.

### Rules that keep it coherent

- **Dependencies point one way.** Kernel knows nothing above it. The Fitter knows its three parts, not the CLI, report or tuner. The edges (Tuner, Report, CLI) use only the public library functions, so anything they do, a user can do.
- **One library function per verb.** `fit`, `predict`, `explain`, `tune`, `profile`, `report`, `inspect`. Each takes plain settings and returns plain data. The CLI adds nothing but argument parsing and formatting.
- **Three ambient services, as Blood effects.** `Trace` (events), `Rng` (every random choice, so a seed fully fixes the model) and `Tasks` (parallelism, with fixed-order reductions so 1 thread and 64 give the same model). Each has swappable handlers, and a silent `Trace` should cost nothing.
- **Training can pause and resume.** The Fitter can run for N more rounds on an existing `Ensemble`. The Tuner depends on this to judge a setting cheaply before investing in it, and it gives us warm starts for free.

## Ideas we build on

Almost everything that makes silvi work was worked out by others first. The main debts:

- **XGBoost:** second-order (Newton) steps with regularised leaves, and learned directions for missing values.
- **LightGBM:** histogram binning and subtraction, leaf-wise growth, native categoricals, low-precision working residuals, and later GOSS and feature bundling.
- **CatBoost:** ordered outcome statistics for categories, and oblivious trees.
- **Others:** Friedman's gradient boosting itself, TreeSHAP contributions, DART, distributional boosting (NGBoost) and explainable boosting (InterpretML).

silvi's own contribution is in how these are put together and shown, not in the ideas themselves.

## Transparency

Inspectability goes as far as we can take it, across the whole library. Nothing silvi does should be a step you have to take on trust, and that includes preprocessing and tuning as much as the trees.

One rule holds throughout: looking inside never changes the model, and it costs nothing when you're not looking.

Visuals of how the model was built are drawn from the `Trace` event record: the learning curve, why a split won, tuning trials and what preprocessing did. Visuals of what the model is need only the model and some rows: each tree, per-feature effects and single-row explanations. Visuals show live in the terminal, in a self-contained HTML report (our own SVG, with an optional WebAssembly model for what-ifs), and in `--watch`.

**Following one observation.** Pick a row and watch it travel through the fitted model, tree after tree. The overview shows its prediction building up from the starting value, one tree's nudge at a time. Step into any tree to see the path the row took: each question it was asked, which way it went, and the leaf value it collected. This needs only the model and the row.

**Questions you can ask a model.**

- **Why not?** Why didn't this tree split on age? See the runners-up for any split and how close they came.
- **What if?** Change one thing about a row, such as its income, and see which trees send it a different way.
- **Rewind.** Scrub back to tree 20 or tree 200 and watch the model go from too simple, to good, to memorising noise.
- **Turn one dial.** Fit the same data with two values of one setting, side by side, to see what the setting really does.
- **Show the preprocessing.** Follow one row from the raw file to what the model sees, including how its missing values were handled.
- **Show the sums.** Open any leaf and see the actual rows and the arithmetic behind its value.
- **Trace a mistake.** Take the worst predictions and find where they went wrong.

**Look-inside commands.** Each stage of the pipeline has a small command that shows its work on your own data: what the reader makes of a file, how a column is sorted into buckets, the best first split, a single tree. They start life as the way we build and check silvi piece by piece, and they stay in the CLI for good as a way to learn how a GBM works.

## Friendliness

Easy to start: one command with sensible defaults trains a good model, and every guess silvi makes is said out loud with the flag that overrides it. Easy to go deeper: each layer (flags, config file, swappable parts, your own loop) is a small step from the one before. The help text is the manual, and error messages say what went wrong and what to try next.

## Forced splits

You can choose the first splits of a tree yourself. The tree starts from your splits, and normal fitting takes over below them. Leaf values are still fitted from the data as usual.

- **Name the variable, and optionally the split point.** If you give only the variable, silvi finds the best split point for it.
- **Every tree by default.** You can limit the forced splits to the first N trees instead.
- **Impossible splits are skipped.** If a forced split would leave too few rows on one side, silvi skips it and tells you.
- **The price is shown.** Forced splits are marked in the tree drawings, with how much worse each was than the split silvi would have chosen.

Forced splits are a constraint handed to the Grower, alongside the monotone and interaction constraints, so every kind of Grower gets them the same way.

## Repeats

`--repeats 10` fits ten models instead of one and averages them. Each repeat gets its own random draws and its own sample of rows, so the luck of any one fit averages out. The result is still one model file, because an average of tree ensembles is just a longer sum of trees. To keep that true, the averaging happens on the raw score, before converting to the outcome's scale.

Where the repeats disagree about a row, the model is unsure about it, so the spread is reported alongside the prediction. It costs ten times the work, so the default is one.

## Tuning

Successive halving combined with a TPE-style search, all written from scratch. It starts from known-good defaults and takes its budget in wall-clock time.

Tuning can be stepped through. Advance one trial or one round of the search at a time and see what was just tried, how it scored, which settings were dropped and why, and what the search will try next and its reason for choosing it. You can also guess the next setting yourself and see whether you beat the tuner.

## Speed targets

- Match LightGBM's CPU training time at the same accuracy. LightGBM sets the standard here.
- A 20k-row fit, including the report, in under 1 s.
- Cold start in under 10 ms.
