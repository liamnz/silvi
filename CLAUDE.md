# silvi

## Goal

A modern gradient boosted tree library that is a joy to use. It builds on 30 years of tree ensemble research, and above all on XGBoost, LightGBM and CatBoost. They are the giants whose shoulders silvi stands on. Speak of them with respect, and credit them for their ideas.

- A beautiful, coherent codebase.
- As transparent as we can make it: visuals of the trees, the training and the tuning, so every step can be seen.
- As friendly as we can make it: easy to get started and easy to go deeper, with impeccable CLI design, great help text and error messages that teach.
- Feature rich and hackable, like the PyTorch of GBMs.
- All-in-one: built-in preprocessing and tuning, so no other tools are needed.

## Constraints

- **Written in Blood** (https://blood-lang.org/).
- **From scratch.** Add a dependency only when there is no other way, and treat it as a cost. XGBoost, LightGBM and CatBoost are our reference points for speed and correctness during development, but they are not shipped with silvi.
- **Fast.** Never trade speed for features. Anything unused should cost nothing. Benchmark performance work.
- **CPU only** for now.
- **CLI only** for now. The CLI is a thin shell: parse arguments, call one public library function, and format the result. All the logic lives in the library, so other interfaces (such as Python) can be added later.
- **Plain statistical language** in the code, CLI, output and docs. Use names like working residual and working weight (not gradient and hessian), loss (not objective), distribution families (Gaussian, Bernoulli, ...), estimating probabilities (not classification), outcome (never target, label or response), contributions (not SHAP values), and held-out data (not validation set).
- **Functional, not object-oriented.** Plain data passed through functions. Swappable parts are small interfaces, with no class hierarchies and no hidden state.
- **Data formats:** read and write CSV, Arrow IPC, Parquet and Vortex.

## Working style

- Development is agentic. Liam judges how it feels ("does it spark joy?"). Claude owns the design and implementation.
- Keep docs light: only this file, README.md (how to run and use silvi), DESIGN.md (the shape of the system) and ROADMAP.md (the intended direction of development). Usage details go in the CLI help. Don't log small decisions; the code is the record. Changing our minds and the architecture is fine.
- **Commit straight to main.** No pull requests or review ceremony.
- **Every piece of work ends at the CLI.** Slice work thin enough that each piece finishes with a `silvi` command Liam can run and see output from, even if the output is intermediate or a prototype.
- **Hand over to build intuition, not to explain everything.** With each piece, give the command to run, what to notice in the output, and one idea about Blood or about how silvi works inside, explained simply. Liam doesn't need every detail. (This format is a starting point; change it if it isn't working.)
- Liam prefers intuitive, example-led explanations.
