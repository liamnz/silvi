# silvi

A fast, transparent gradient boosted tree library and CLI, written from scratch in [Blood](https://blood-lang.org/). Named for silviculture, the craft of growing and tending forests.

## Status

Just starting. Blood is an early pre-alpha, and so is silvi. So far silvi can read a CSV file, sort a column into buckets, find the best first split, grow one tree, fit a model of many trees for an outcome that is a number or a yes or no, save it and predict with it, showing its work at each step.

## Set up

silvi is written in Blood, so you need the Blood compiler once. On macOS or Linux, run this in a terminal:

```
curl -fsSLO https://github.com/anomalyco/blood/raw/HEAD/tools/install/install.sh && sh install.sh
export PATH="$HOME/.blood/bin:$PATH"
```

Add the `export` line to your shell's start-up file (`~/.zshrc` on a Mac) so `blood` is found in new terminals. macOS needs the Xcode Command Line Tools (`xcode-select --install`), and Linux needs Clang 16 or newer. On Windows, the simplest route is to use WSL and follow the Linux steps.

Then get silvi and build it:

```
git clone https://github.com/liamnz/silvi && cd silvi
blood build silvi_cli.main -o bin/silvi
```

That makes one program, `bin/silvi`. After pulling new changes, run the build line again. `blood test` runs the tests.

## Using silvi

```
bin/silvi --help                                     # the list of commands
bin/silvi columns data/california_housing.csv        # what silvi reads from a file
bin/silvi bins data/california_housing.csv median_income --buckets 12   # one column sorted into buckets
bin/silvi split data/california_housing.csv --outcome median_house_value # the best first question a tree can ask
bin/silvi tree data/california_housing.csv --outcome median_house_value --leaves 6   # one whole tree
bin/silvi fit data/california_housing.csv --outcome median_house_value    # fit a model and watch the loss fall
bin/silvi predict data/california_housing.csv        # predict with the model that fit saved in model.silvi
bin/silvi fit data/california_pricey.csv --outcome pricey                # a yes or no outcome: estimate its probability
bin/silvi predict data/california_pricey.csv --save predictions.csv --keep all   # save the probabilities beside the data
bin/silvi bench                                      # how fast the kernel is on this machine
```

To compare the kernel with the same steps hand-written in C:

```
clang -O3 -march=native bench/kernel_reference.c -o bin/kernel_reference && bin/kernel_reference
```

`data/california_housing.csv` is the California housing data from the 1990 census: 20,640 districts, with the median house value as the outcome. `data/california_pricey.csv` is the same districts with the value replaced by `pricey`: yes when it is above $300,000.

The CLI help is the manual. If something isn't clear from `--help`, that's a bug in the help.

## Thanks

silvi stands on the shoulders of XGBoost, LightGBM and CatBoost. Nearly every idea in it was theirs first.

## Licence

MIT or Apache 2.0, at your choice.
