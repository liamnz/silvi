# silvi

## Goal

A modern gradient boosted tree library that is a joy to use. It builds on 30 years of tree ensemble research, and above all on XGBoost, LightGBM and CatBoost. They are the giants whose shoulders silvi stands on. Speak of them with respect, and credit them for their ideas.

- A beautiful, coherent codebase.
- The most transparent GBM: visuals of the trees, the training and the tuning, so every step can be seen.
- The friendliest GBM: easy to get started and easy to go deeper, with impeccable CLI design, great help text and error messages that teach.
- Feature rich and hackable, like the PyTorch of GBMs.
- All-in-one: built-in preprocessing and tuning, so no other tools are needed.

## Constraints

- **Written in Blood** (https://blood-lang.org/).
- **From scratch.** The core of silvi, everything that makes it a GBM, is our own code. Blood's standard library and the Blood team's own packages (such as arrow, csv and toml) are welcome where they fit and pass our tests. A package from anyone else needs Liam's yes first, and is a cost. XGBoost, LightGBM and CatBoost are our reference points for speed and correctness during development, but they are not shipped with silvi.
- **Fast.** Never trade speed for features. Anything unused should cost nothing. Benchmark performance work.
- **CPU only** for now.
- **CLI only** for now. The CLI is a thin shell: parse arguments, call one public library function, and format the result. All the logic lives in the library, so other interfaces (such as Python) can be added later.
- **Plain statistical language** in the code, CLI, output and docs. Use names like working residual and working weight (not gradient and hessian), loss (not objective), plainly named distribution families (normal and binary, not Gaussian and Bernoulli), estimating probabilities (not classification), outcome (never target, label or response), contributions (not SHAP values), held-out data (not validation set), and error and root mean squared error (not miss or typical miss).
- **Functional, not object-oriented.** Plain data passed through functions. Swappable parts are small interfaces, with no class hierarchies and no hidden state.
- **Data formats:** read and write CSV, Arrow IPC, Parquet and Vortex.

## Working style

- Development is agentic. Liam judges how it feels ("does it spark joy?"). Claude owns the design and implementation.
- **No comments in the source.** The code is the record of what silvi does. If something needs explaining, use a clearer name, a smaller function or a test, and put the reason for an odd choice in the commit message. The only exception is comment syntax that does a job, such as a doc comment Blood turns into help text.
- Keep docs light: only this file, README.md (how to run and use silvi), DESIGN.md (the shape of the system) and ROADMAP.md (the intended direction of development). Usage details go in the CLI help. Don't log small decisions; the code is the record. Changing our minds and the architecture is fine.
- **Commit straight to main.** No pull requests or review ceremony.
- **Every piece of work ends at the CLI.** Slice work thin enough that each piece finishes with a `silvi` command Liam can run and see output from, even if the output is intermediate or a prototype.
- **Tidy as we go, without being asked.** Each piece of work ends with a coherence pass over the code it touched, before the handover. After every few features, do the same for the whole codebase against DESIGN.md. A pass doesn't change what silvi does, so make its decisions without asking Liam, and ask only if something would change how silvi looks or behaves. What to look for:
  - Does each file hold one stage, and use only the files above it in DESIGN.md's list?
  - Is anything `pub` that only the library uses? Is anything unused?
  - Is each fact stated once, or do several structs carry the same fields?
  - Does a function receive more than it needs? Is one bundle being handed to everything?
  - Do all the families take one path, with any fast path named?
  - Is the CLI doing arithmetic, or the library talking about flags?
  - Does one name mean one thing? Would a line or a function read better in two?
  - Do DESIGN.md, ROADMAP.md and README.md still describe the code?
  - Check it: record every command's output before and compare after. Reordering floating-point sums can tip a near-tied split, so compare models tree by tree and say so if a figure moves.
- **Hand over to build intuition, not to explain everything.** With each piece, give the command to run, what to notice in the output, and one idea about Blood or about how silvi works inside, explained simply. Liam doesn't need every detail. (This format is a starting point; change it if it isn't working.)
- Liam prefers intuitive, example-led explanations.

## Writing Blood

Blood is new, so write it the way its makers do, not the way another language would.

1. **Read before writing.** Blood's own instructions for coding agents are in `.claude/skills/blood/` (copied from the Blood repo under its MIT licence), with the compiler team's style guide and naming lexicon in its `references/`. Start there, not from memory.
2. **Copy the locals.** Before writing something new, find how Blood's standard library or first-party packages do something similar and follow its shape.
3. **Let the tools judge.** `blood check`, `blood lint` and `blood test` must pass before a handover.
4. **Do an accent check.** After each piece, a fresh reviewer that didn't write the code compares it with the style guide, looking for habits borrowed from other languages.
5. **Keep up with the language.** The Blood version is pinned by `toolchain` in `workspace.blood` (now 0.0.21). When upgrading, refresh `.claude/skills/blood/` from the same release.

The kernel's inner loops may be plainer and lower-level than the rest for the sake of speed. Keep that code small and walled off.
