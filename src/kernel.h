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

#pragma once

#include <stdlib.h>
typedef enum
{
	kOutputVariableIndexPriceAtBrownianPathEnd  = 0,
	kOutputVariableIndexCallOptionPrice         = 1,
	kOutputVariableIndexPutOptionPrice          = 2,
	kOutputVariableIndexValueAtRisk             = 3,
	kOutputVariableIndexMax,
} OutputVariableIndex;

typedef enum
{
	kIntegratedBrownianMotionConfigFrequencyIndexDays   = 0,
	kIntegratedBrownianMotionConfigFrequencyIndexMonths = 1,
	kIntegratedBrownianMotionConfigFrequencyIndexYears  = 2,
	kIntegratedBrownianMotionConfigFrequencyIndexMax,
} IntegratedBrownianMotionConfigFrequencyIndex;

typedef enum
{
	kIntegratedBrownianMotionConfigFrequencyDays    = 252,
	kIntegratedBrownianMotionConfigFrequencyMonths  = 12,
	kIntegratedBrownianMotionConfigFrequencyYears   = 1,
} IntegratedBrownianMotionConfigFrequency;

/**
 *	@brief	Model parameters consumed by the kernels. The command-line
 *		parser fills these in directly, so the kernels do not depend
 *		on the demo's command-line handling.
 */
typedef struct
{
	unsigned int    frequencyIndex;
	double          initialPortfolioValue;
	double          strikePrice;
	double          quantileProbability;
	double          maturityTime;
} KernelParameters;

/**
 *	@brief	Simulate a single integrated Brownian motion path from `t = 0` to
 *		`t = maturityTime` in `numberOfSteps` steps and return the portfolio
 *		value at the end of the path. The white-noise increment uses
 *		`UxHwDoubleGaussDist`: in UxHw mode this returns the full standard
 *		normal distribution, yielding a distributional value at path end; in
 *		Monte Carlo mode it returns a single sample, yielding one Monte Carlo
 *		sample value. The implementation is an adaptation of the original
 *		Python code in
 *		https://github.com/LechGrzelak/QuantFinanceBook/blob/master/PythonCodes/Chapter%2002/Fig02_01.py#L10
 *
 *	@param	numberOfSteps		: Number of time steps to simulate.
 *	@param	maturityTime		: The time at which the path ends.
 *	@param	initialPortfolioValue	: The initial portfolio value.
 *	@return	double			: Returns the portfolio value at the end of the path.
 */
double
integratedBrownianMotionSinglePath(
	size_t  numberOfSteps,
	double  maturityTime,
	double  initialPortfolioValue);

/**
 *	@brief	UxHw-mode calculation kernel. Computes the selected output(s) using
 *		distributional arithmetic on a single path. Writes per-output results
 *		into `outputVariables` and the single distributional path value / payoff
 *		into `monteCarloOutputSamples[0]`.
 *
 *	@param	parameters		: The model parameters.
 *	@param	outputSelect		: Which output to compute, or `kOutputVariableIndexMax` for all.
 *	@param	outputVariables		: Array of size `kOutputVariableIndexMax` to fill.
 *	@param	monteCarloOutputSamples	: Single-element array for the distributional result.
 *	@return	double			: Returns the value of the selected output (or the Value at Risk output when all outputs are selected).
 */
double
calculateOutputUxHw(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples);

/**
 *	@brief	Monte Carlo calculation kernel. Runs
 *		`numberOfMonteCarloIterations` independent paths into
 *		`monteCarloOutputSamples` for each selected output and computes the
 *		selected output(s) over the sample array using `fmax`-based payoff math
 *		(no UxHw distributional API). Writes per-output results into
 *		`outputVariables`.
 *
 *	@param	parameters			: The model parameters.
 *	@param	outputSelect			: Which output to compute, or `kOutputVariableIndexMax` for all.
 *	@param	numberOfMonteCarloIterations	: Number of independent paths to simulate.
 *	@param	outputVariables			: Array of size `kOutputVariableIndexMax` to fill.
 *	@param	monteCarloOutputSamples		: Array of `numberOfMonteCarloIterations` doubles, filled with samples.
 *	@return	double				: Returns the value of the selected output (or the Value at Risk output when all outputs are selected).
 */
double
calculateOutputMonteCarlo(
	const KernelParameters *    parameters,
	size_t                      outputSelect,
	size_t                      numberOfMonteCarloIterations,
	double *                    outputVariables,
	double *                    monteCarloOutputSamples);
