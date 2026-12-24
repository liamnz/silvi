# silvi

A fast, transparent gradient boosted tree library and CLI, written from scratch in [Blood](https://blood-lang.org/). Named for silviculture, the craft of growing and tending forests.

## Status

Just starting. Blood is an early pre-alpha, and silvi has no code yet.

## Build and test

Install Blood from [blood-lang.org](https://blood-lang.org/), then:

```
blood test      # run the tests
blood run       # build and run silvi
```

These are Blood's standard commands. They'll be confirmed here once the first code lands.

## Using silvi

```
silvi fit houses.csv --outcome price     # train, then write houses.silvi and a report
silvi predict houses.silvi new.csv      # predictions
silvi --help                            # everything else
```

The CLI help is the manual. If something isn't clear from `--help`, that's a bug in the help.

## Thanks

silvi stands on the shoulders of XGBoost, LightGBM and CatBoost. Nearly every idea in it was theirs first.

## Licence

MIT or Apache 2.0, at your choice.
