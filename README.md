[<img src="https://assets.signaloid.io/add-to-signaloid-cloud-logo-dark-latest.png#gh-dark-mode-only" alt="[Add to signaloid.io]" height="30">](https://signaloid.io/repositories?connect=https://github.com/signaloid/Signaloid-Demo-Finance-OosterleeGrzelakBookIntegratedBrownianMotionExample#gh-dark-mode-only)
[<img src="https://assets.signaloid.io/add-to-signaloid-cloud-logo-light-latest.png#gh-light-mode-only" alt="[Add to signaloid.io]" height="30">](https://signaloid.io/repositories?connect=https://github.com/signaloid/Signaloid-Demo-Finance-OosterleeGrzelakBookIntegratedBrownianMotionExample#gh-light-mode-only)

# Integrated Brownian Motion Application from Oosterlee-Grzelak Book

A stochastic-integral simulation that computes the distribution of an integrated Brownian motion at maturity, the payoffs of call and put options on it, and its Value at Risk.

## Overview

Stochastic integrals of a Brownian motion against itself are a basic building block of quantitative finance models. This application simulates the integral of a Brownian motion $W$ with respect to itself, on a grid of time steps, based on the implementation in the Oosterlee-Grzelak book [1, 2].

A Monte Carlo simulation of this integral typically uses thousands to hundreds of thousands of paths, each over a grid of time steps, for example 252 trading days per year. When running on the Signaloid UxHw® acceleration platform, the application replaces the single random sample for each time step with the full distribution of the step. A single pass over the time steps gives the distribution across all paths. The same source code also runs natively as a Monte Carlo simulation, using the UxHw compatibility layer with the GNU Scientific Library (GSL) [3].

### Features

This application calculates:
- **Portfolio value at the end of the path**: The distribution of the integrated Brownian motion at maturity.
- **Call option payoff**: The distribution of $\max(I(T) - K, 0)$ for a strike $K$.
- **Put option payoff**: The distribution of $\max(K - I(T), 0)$.
- **Value at Risk**: A quantile, by default 5 percent, of the change $I(T) - I_0$.

## Getting started

### Cloning the repository

The correct way to clone this repository to get the submodules is:
```sh
git clone --recursive git@github.com:signaloid/Signaloid-Demo-Finance-OosterleeGrzelakBookIntegratedBrownianMotionExample.git
```

If you forgot to clone with `--recursive` and end up with empty submodule directories, you can remedy this with:
```sh
git submodule update --init
```

## Running on Signaloid Cloud Developer Platform

To run this application on the [Signaloid Cloud Developer Platform](https://signaloid.io), you need a Signaloid account. You can sign up using [this link](https://get.signaloid.io).

Once you have an account, click the "add to signaloid.io" button at the top of this README to connect this repository to the platform and run the application.

### Choosing a core

Use a Mercury core. The default core in `signaloid.yaml` is a Mercury core at precision 32. Each time step multiplies the running value of $W$, the sum of all earlier increments, by a new increment and adds the product to $I$. So $W$ and $I$ both depend on the same increments, and only a core that tracks that dependence gives the right distribution. These results were checked against a native Monte Carlo reference with 1,000,000 iterations:

| Core type | Outputs it supports |
|---|---|
| Mercury | All. At precision 32 the means are within about 2 percent of the Monte Carlo reference, the mean of `-S 0` is within 0.001 of zero, and the variances are within about 6 percent. |
| Rome, Athens | Not suitable. With basic dependency tracking the distributions are far too wide: the variance of `-S 0` is about 100 instead of 0.5. Without dependency tracking the dependence is lost and the skew of $I(T)$ disappears: the call option payoff `-S 1` reads 0.031 instead of 0.094, and the Value at Risk `-S 3` reads -1.03 instead of -0.52. A higher precision does not help. |

## Running locally

You can compile and run this application locally as a native Monte Carlo implementation using GSL to generate samples.

### Prerequisites

The native build needs GNU Make, a C compiler, and GSL.

On Linux (Debian/Ubuntu):
```bash
sudo apt-get install -y build-essential libgsl-dev
```

On macOS, install the Xcode Command Line Tools and then install GSL with [Homebrew](https://brew.sh):
```bash
xcode-select --install
brew install gsl
```

### Compilation

From the repository root:
```bash
make local-build
```

This builds the native Monte Carlo executable `demo-native-mc` at the repository root, against the UxHw compatibility shim in `submodules/compat`. Run `make clean` to remove the build artifacts.

### Execution

Run in Monte Carlo mode with 100,000 iterations for the call option payoff:
```bash
./demo-native-mc -M 100000 -S 1
```

The results are in `data.out`.
The first line has the execution time in microseconds.
For a distribution output, the next lines have the 100,000 output samples.
For the Value at Risk, `-S 3`, the next line has the Monte Carlo estimate, the quantile of the 100,000 samples.
Monte Carlo mode needs a single output (`-S 0` to `-S 3`).

> **Note:** Without `-M`, the native build evaluates each output once, with a *single sample* from the compatibility layer, so every output prints one sample. The distributional result comes from running on the Signaloid platform. Use Monte Carlo mode (`-M N`) for a representative native result.

## Command-line options

| Short | Long | Type | Default | Description |
|-------|------|------|---------|-------------|
| `-S` | `--select-output` | int | all outputs | Select an output, 0 to 3, or 4 for all outputs. See [Outputs](#outputs) |
| `-o` | `--output` | string | - | Write the outputs to a CSV file. Not supported with `-M` |
| `-M` | `--multiple-executions` | int | 1 | Number of Monte Carlo iterations (only needed for local execution) |
| `-T` | `--time` | flag | false | Print the execution time of the kernel |
| `-j` | `--json` | flag | false | Print the outputs in JSON format |
| `-h` | `--help` | flag | false | Display the help message |
| | `--frequency`, `--frequency-index` | int | 0 | Time step frequency: 0 is daily (252 steps per year), 1 is monthly (12 steps per year), 2 is yearly (1 step per year) |
| | `--initial-value`, `--initial-portfolio-value` | double | 0.0 | Initial value $I_0$ |
| | `--strike`, `--strike-price` | double | 0.75 | Strike $K$ of the call and put options |
| | `--quantile`, `--quantile-probability` | double | 0.05 | Quantile probability for the Value at Risk, in (0, 1) |
| | `--maturity-time`, `--maturity-time-years` | double | 1.0 | Time horizon $T$ in years |

**Note**: When running on Signaloid's platform, do not set `-M`. The platform's distribution arithmetic gives the output distributions in a single execution, and `-M` selects the sample-statistics path.

## Outputs

| `-S` | Output | Type | Description |
|------|--------|------|-------------|
| 0 | `Portfolio value at Brownian path end` | Distribution | The integrated Brownian motion $I(T)$ at maturity. |
| 1 | `Call option payoff` | Distribution | The call option payoff $\max(I(T) - K, 0)$. Its mean is the expected payoff. |
| 2 | `Put option payoff` | Distribution | The put option payoff $\max(K - I(T), 0)$. Its mean is the expected payoff. |
| 3 | `Value at Risk` | Scalar | The `--quantile` quantile of the change $I(T) - I_0$. |
| 4 | All outputs (default) | | |

Each output simulates its own path, so in the all-outputs mode the four outputs come from independent noise.

## Model

The time horizon $[0, T]$ is divided into $N$ steps of length $\Delta t = T / N$, where $N$ is $T$ times the steps per year of `--frequency`, rounded to the nearest integer and at least 1. With $Z_k$ independent standard Gaussian variables, each step updates

$$\Delta W_k = \sqrt{\Delta t}\, Z_k, \qquad W_{k+1} = W_k + \Delta W_k, \qquad I_{k+1} = I_k + W_k\, \Delta W_k$$

from $W_0 = 0$ and $I_0$ given by `--initial-value`. The integrand $W_k$ is the value of $W$ at the start of each step, as in the book's code [1], so the sum is the Itô sum and telescopes to

$$I(T) = I_0 + \tfrac{1}{2} W(T)^2 - \tfrac{1}{2} \sum_{k} \Delta W_k^2$$

As the number of steps grows, $\sum_k \Delta W_k^2$ tends to $T$, so $I(T)$ tends to the Itô integral $\int_0^T W\,dW = \tfrac{1}{2}\left(W(T)^2 - T\right)$ plus $I_0$, a shifted and scaled $\chi^2_1$ variable. Its mean is $I_0$ and its variance is $T^2/2 - T^2/(2N)$, which tends to $T^2 / 2$. It is right-skewed and almost bounded below by $I_0 - T/2$, which is why the option payoffs and the Value at Risk are not symmetric about the mean.

The options are written on $I(T)$ itself, with no drift and no discounting. The Value at Risk is the `--quantile` quantile of the change $I(T) - I_0$. With the defaults it is close to $-T/2$, because $I(T)$ rarely falls below $I_0 - T/2$.

## Implementation details

### One path function, two backends

The path is simulated once per output by `integratedBrownianMotionSinglePath()` in `kernel.c`, which draws each $Z_k$ with `UxHwDoubleGaussDist(0, 1)`:

- **Monte Carlo** (native build, GSL compatibility layer): `UxHwDoubleGaussDist` returns one random sample, so each call gives one sample of $I(T)$. The Monte Carlo kernel in `integrated-brownian-motion-monte-carlo.c` calls it once per iteration, computes the option payoffs with `fmax`, and takes the Value at Risk as the quantile of the sorted samples.
- **Distributional** (Signaloid platform): `UxHwDoubleGaussDist` returns the full standard Gaussian distribution, so a single call gives the distribution of $I(T)$. The UxHw kernel in `integrated-brownian-motion-uxhw.c` computes the option payoffs and the Value at Risk directly on that distribution.

### Option payoffs on a distribution

A payoff $\max(X, 0)$ of a distribution $X$ is a mixture of the positive part of $X$ and a point mass at zero. The UxHw kernel computes the probability $p = P(X > 0)$ with `UxHwDoubleProbabilityGT`, truncates $X$ to its positive support with `UxHwDoubleLimitDistributionSupport`, and mixes the truncated distribution with zero in proportion $p$ with `UxHwDoubleMixture`. When $p$ is zero the payoff is exactly zero. The Value at Risk is one call to `UxHwDoubleQuantile`.

## Expected results

Native Monte Carlo, 1,000,000 iterations, `GSL_RNG_SEED=1`, default parameters (252 daily steps over one year, $I_0 = 0$, $K = 0.75$, 5 percent quantile):

| `-S` | Output | Mean | Variance |
|------|--------|------|----------|
| 0 | `Portfolio value at Brownian path end` | -0.0008 | 0.497 |
| 1 | `Call option payoff` | 0.0944 | 0.156 |
| 2 | `Put option payoff` | 0.845 | 0.182 |
| 3 | `Value at Risk` | -0.522 | |

The mean of $I(T)$ is close to $I_0 = 0$, and its variance is close to $T^2/2 - T^2/(2N) = 0.498$ for $N = 252$ steps. The call option is in the money on only about 11 percent of the paths, and its payoff has a long right tail. Its standard deviation is about four times its mean. A mean alone would hide that tail.

## Repository structure

```
.
├── README.md                                    # This file
├── Makefile                                     # Native Monte Carlo build (make local-build)
├── signaloid.yaml                               # Signaloid platform configuration
├── inputs/                                      # No input files are needed
├── src/
│   ├── main.c                                   # Entry point and output handling
│   ├── kernel.c                                 # Path simulation and per-output dispatch
│   ├── integrated-brownian-motion-uxhw.c        # UxHw kernels (one distributional pass)
│   ├── integrated-brownian-motion-monte-carlo.c # Monte Carlo kernels (one sample per iteration)
│   ├── utilities.c                              # Command-line parsing
│   └── config.mk                                # Source list for the Signaloid build
└── submodules/
    ├── common/                                  # Command-line parsing and output routines
    └── compat/                                  # UxHw compatibility layer for native builds
```

## References

1. L. A. Grzelak, Python code for Figure 2.1, "Integrated Brownian motion", [QuantFinanceBook repository](https://github.com/LechGrzelak/QuantFinanceBook/blob/master/PythonCodes/Chapter%2002/Fig02_01.py).
2. C. W. Oosterlee and L. A. Grzelak, "Mathematical Modeling and Computation in Finance: With Exercises and Python and MATLAB Computer Codes," World Scientific, 2019.
3. [GNU Scientific Library](https://www.gnu.org/software/gsl/)
4. [Signaloid Developer Documentation](https://docs.signaloid.io)
5. [UxHw API Reference](https://docs.signaloid.io/docs/uxhw-api/)

## License

See [LICENSE](LICENSE).
