/*
 *	Copyright (c) 2024-2026, Signaloid.
 *
 *	Permission is hereby granted, free of charge, to any person obtaining a copy
 *	of this software and associated documentation files (the "Software"), to deal
 *	in the Software without restriction, including without limitation the rights
 *	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 *	copies of the Software, and to permit persons to whom the Software is
 *	furnished to do so, subject to the following conditions:
 *
 *	The above copyright notice and this permission notice shall be included in all
 *	copies or substantial portions of the Software.
 *
 *	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *	SOFTWARE.
 */

#include <stddef.h>
#include <stdbool.h>
#include <math.h>
#include <uxhw.h>
#include "kernel.h"
#include "integrated-brownian-motion-uxhw.h"
#include "integrated-brownian-motion-monte-carlo.h"

double
integratedBrownianMotionSinglePath(
	size_t  numberOfSteps,
	double  maturityTime,
	double  initialPortfolioValue)
{
	double  dt;
	double  sqrtDt;
	double  Z;
	double  dW;
	double  W;
	double  I2;

	/*
	 *	Guard against a zero step count, which would otherwise produce a
	 *	non-finite `dt` and propagate inf/NaN through the path.
	 */
	if (numberOfSteps == 0)
	{
		numberOfSteps = 1;
	}

	dt      = maturityTime / numberOfSteps;
	sqrtDt  = pow(dt, 0.5);

	I2  = initialPortfolioValue;
	W   = 0;

	for (size_t ii = 0; ii < numberOfSteps; ii++)
	{
		/*
		 *	Accumulate with `W` at the start of the step, before adding
		 *	the increment, as in the book's code. This is the Ito sum,
		 *	which converges to (W(T)^2 - T) / 2.
		 */
		Z   = UxHwDoubleGaussDist(0.0, 1.0);
		dW  = sqrtDt * Z;
		I2  = I2 + W * dW;
		W   = W + dW;
	}

	return I2;
}

/*
 *	Translate the user-selected reporting frequency into a count of simulation
 *	time steps over the given maturity time.
 */
static size_t
numberOfStepsForFrequency(const KernelParameters * parameters)
{
	double  stepsPerYear;
	double  steps;

	if (parameters->frequencyIndex == kIntegratedBrownianMotionConfigFrequencyIndexDays)
	{
		stepsPerYear = (double) kIntegratedBrownianMotionConfigFrequencyDays;
	}
	else if (parameters->frequencyIndex == kIntegratedBrownianMotionConfigFrequencyIndexMonths)
	{
		stepsPerYear = (double) kIntegratedBrownianMotionConfigFrequencyMonths;
	}
	else
	{
		stepsPerYear = (double) kIntegratedBrownianMotionConfigFrequencyYears;
	}

	/*
	 *	`maturityTime` is in years and is routinely fractional (the no-OS
	 *	build uses 2/252). Convert to an integer only after multiplying by
	 *	the step frequency, otherwise every sub-year maturity truncates to
	 *	zero steps. Round rather than truncate the product as well: a whole
	 *	number of steps can still land just below the integer in binary
	 *	floating point, so truncation would silently drop a step.
	 */
	steps = round(parameters->maturityTime * stepsPerYear);

	/*
	 *	Written as a negated `>=` so that a NaN maturity time also falls
	 *	through to the single-step floor below.
	 */
	if (!(steps >= 1.0))
	{
		steps = 1.0;
	}

	return (size_t) steps;
}

double
calculateOutputUxHw(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples)
{
	double  result = 0.0;
	double  priceAtBrownianPathEnd;
	double  payoff;
	double  valueAtRisk;
	size_t  numberOfSteps;
	bool    calculateAllOutputs;

	calculateAllOutputs = (outputSelect == kOutputVariableIndexMax);
	numberOfSteps       = numberOfStepsForFrequency(parameters);

	if (calculateAllOutputs || (outputSelect == kOutputVariableIndexPriceAtBrownianPathEnd))
	{
		priceAtBrownianPathEnd = integratedBrownianMotionSinglePath(
			numberOfSteps,
			parameters->maturityTime,
			parameters->initialPortfolioValue
		);
		monteCarloOutputSamples[0] = priceAtBrownianPathEnd;

		result = outputVariables[kOutputVariableIndexPriceAtBrownianPathEnd] = priceAtBrownianPathEnd;
	}

	if (calculateAllOutputs || (outputSelect == kOutputVariableIndexCallOptionPrice))
	{
		/*
		 *	Unlike the Euler/Milstein GBM discretisation demos, we do not
		 *	shrink the number of steps to 1 for option pricing here: this
		 *	demo's discretised path integral is materially sensitive to the
		 *	step count (its variance scales with 1 / numberOfSteps), so
		 *	collapsing it to a single step would give the option/VaR outputs
		 *	a different, coarser "price at maturity" distribution than the
		 *	one reported by the price-at-maturity output itself. We therefore
		 *	reuse the same `numberOfSteps` path as that output.
		 *
		 *	First, calculate the distribution of prices at maturity, then
		 *	calculate the payoff based on price at maturity and strike price.
		 */
		priceAtBrownianPathEnd = integratedBrownianMotionSinglePath(
			numberOfSteps,
			parameters->maturityTime,
			parameters->initialPortfolioValue
		);

		payoff = callOptionPayoffUxHw(priceAtBrownianPathEnd, parameters->strikePrice);
		monteCarloOutputSamples[0] = payoff;

		result = outputVariables[kOutputVariableIndexCallOptionPrice] = payoff;
	}

	if (calculateAllOutputs || (outputSelect == kOutputVariableIndexPutOptionPrice))
	{
		/*
		 *	See the comment in the call option branch above for the rationale
		 *	behind the number of steps and the recomputation of the
		 *	distribution of prices at maturity.
		 */
		priceAtBrownianPathEnd = integratedBrownianMotionSinglePath(
			numberOfSteps,
			parameters->maturityTime,
			parameters->initialPortfolioValue
		);

		payoff = putOptionPayoffUxHw(priceAtBrownianPathEnd, parameters->strikePrice);
		monteCarloOutputSamples[0] = payoff;

		result = outputVariables[kOutputVariableIndexPutOptionPrice] = payoff;
	}

	if (calculateAllOutputs || (outputSelect == kOutputVariableIndexValueAtRisk))
	{
		/*
		 *	For Value at Risk we integrate the full path to time T.
		 *
		 *	First, calculate the distribution of prices at maturity, then
		 *	calculate the Value at Risk by taking the quantile of the
		 *	simulated returns, i.e., the final distribution minus the
		 *	initial value.
		 */
		priceAtBrownianPathEnd = integratedBrownianMotionSinglePath(
			numberOfSteps,
			parameters->maturityTime,
			parameters->initialPortfolioValue
		);

		valueAtRisk                 = computeValueAtRiskUxHw(priceAtBrownianPathEnd, parameters->quantileProbability, parameters->initialPortfolioValue);
		monteCarloOutputSamples[0]  = valueAtRisk;

		result = outputVariables[kOutputVariableIndexValueAtRisk] = valueAtRisk;
	}

	return result;
}

double
calculateOutputMonteCarlo(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	size_t                      numberOfMonteCarloIterations,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples)
{
	double  result = 0.0;
	double  priceAtBrownianPathEnd;
	double  payoff;
	double  valueAtRisk;
	size_t  numberOfSteps;
	bool    calculateAllOutputs;

	calculateAllOutputs = (outputSelect == kOutputVariableIndexMax);
	numberOfSteps       = numberOfStepsForFrequency(parameters);

	if (calculateAllOutputs || (outputSelect == kOutputVariableIndexPriceAtBrownianPathEnd))
	{
		priceAtBrownianPathEnd = integratedBrownianMotionMonteCarlo(
			numberOfMonteCarloIterations,
			numberOfSteps,
			parameters->maturityTime,
			parameters->initialPortfolioValue,
			monteCarloOutputSamples
		);

		result = outputVariables[kOutputVariableIndexPriceAtBrownianPathEnd] = priceAtBrownianPathEnd;
	}

	if (calculateAllOutputs || (outputSelect == kOutputVariableIndexCallOptionPrice))
	{
		/*
		 *	First, calculate the samples of prices at maturity.
		 *	Next, calculate the payoff based on price at maturity and strike
		 *	price. We replace the price values in `monteCarloOutputSamples`
		 *	with the payoff values.
		 */
		integratedBrownianMotionMonteCarlo(
			numberOfMonteCarloIterations,
			numberOfSteps,
			parameters->maturityTime,
			parameters->initialPortfolioValue,
			monteCarloOutputSamples
		);

		payoff = callOptionPayoffMonteCarlo(
			monteCarloOutputSamples,
			monteCarloOutputSamples,
			numberOfMonteCarloIterations,
			parameters->strikePrice
		);

		result = outputVariables[kOutputVariableIndexCallOptionPrice] = payoff;
	}

	if (calculateAllOutputs || (outputSelect == kOutputVariableIndexPutOptionPrice))
	{
		integratedBrownianMotionMonteCarlo(
			numberOfMonteCarloIterations,
			numberOfSteps,
			parameters->maturityTime,
			parameters->initialPortfolioValue,
			monteCarloOutputSamples
		);

		payoff = putOptionPayoffMonteCarlo(
			monteCarloOutputSamples,
			monteCarloOutputSamples,
			numberOfMonteCarloIterations,
			parameters->strikePrice
		);

		result = outputVariables[kOutputVariableIndexPutOptionPrice] = payoff;
	}

	if (calculateAllOutputs || (outputSelect == kOutputVariableIndexValueAtRisk))
	{
		/*
		 *	First, calculate the samples of prices at maturity.
		 *	Next, calculate the Value at Risk by taking the quantile of the
		 *	simulated returns, i.e., the final distribution minus the initial
		 *	value. Finally, fill `monteCarloOutputSamples` with the (scalar)
		 *	Value at Risk so that downstream printing/saving code sees a
		 *	uniform sample array.
		 */
		integratedBrownianMotionMonteCarlo(
			numberOfMonteCarloIterations,
			numberOfSteps,
			parameters->maturityTime,
			parameters->initialPortfolioValue,
			monteCarloOutputSamples
		);

		valueAtRisk = computeValueAtRiskMonteCarlo(
			monteCarloOutputSamples,
			parameters->initialPortfolioValue,
			numberOfMonteCarloIterations,
			parameters->quantileProbability
		);

		for (size_t ii = 0; ii < numberOfMonteCarloIterations; ii++)
		{
			monteCarloOutputSamples[ii] = valueAtRisk;
		}

		result = outputVariables[kOutputVariableIndexValueAtRisk] = valueAtRisk;
	}

	return result;
}
