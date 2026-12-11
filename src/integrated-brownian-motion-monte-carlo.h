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

/**
 *	@brief	Calculate and return the portfolio value at the end of the
 *		integrated Brownian motion path, with one independent sample path per
 *		Monte Carlo iteration.
 *
 *	@param	numberOfMonteCarloIterations	: Number of Monte Carlo iterations to run.
 *	@param	numberOfSteps			: Number of time steps that will be simulated.
 *	@param	maturityTime			: The time at which each path ends.
 *	@param	initialPortfolioValue		: The initial portfolio value.
 *	@param	monteCarloOutputSamples		: A pointer to an array where samples for each different path are stored.
 *	@return	double				: Returns the last element of `monteCarloOutputSamples`.
 */
double
integratedBrownianMotionMonteCarlo(
	size_t      numberOfMonteCarloIterations,
	size_t      numberOfSteps,
	double      maturityTime,
	double      initialPortfolioValue,
	double *    monteCarloOutputSamples);

/**
 *	@brief	Calculate the call option payoff for each Monte Carlo sample as
 *		`fmax(stockPriceAtMaturity - strikePrice, 0)` and write the result
 *		into `payoffs`. `payoffs` and `stockPricesAtMaturity` may alias for
 *		in-place computation.
 *
 *	@param	payoffs				: Output array of payoffs (length `numberOfMonteCarloIterations`).
 *	@param	stockPricesAtMaturity		: Input array of portfolio values at the Brownian path end.
 *	@param	numberOfMonteCarloIterations	: Number of Monte Carlo samples.
 *	@param	strikePrice			: The strike price of the asset.
 *	@return double				: Returns the payoff for the last sample.
 */
double
callOptionPayoffMonteCarlo(
	double *        payoffs,
	const double *  stockPricesAtMaturity,
	size_t          numberOfMonteCarloIterations,
	double          strikePrice);

/**
 *	@brief	Calculate the put option payoff for each Monte Carlo sample as
 *		`fmax(strikePrice - stockPriceAtMaturity, 0)` and write the result
 *		into `payoffs`. `payoffs` and `stockPricesAtMaturity` may alias for
 *		in-place computation.
 *
 *	@param	payoffs				: Output array of payoffs (length `numberOfMonteCarloIterations`).
 *	@param	stockPricesAtMaturity		: Input array of portfolio values at the Brownian path end.
 *	@param	numberOfMonteCarloIterations	: Number of Monte Carlo samples.
 *	@param	strikePrice			: The strike price of the asset.
 *	@return double				: Returns the payoff for the last sample.
 */
double
putOptionPayoffMonteCarlo(
	double *        payoffs,
	const double *  stockPricesAtMaturity,
	size_t          numberOfMonteCarloIterations,
	double          strikePrice);

/**
 *	@brief	Calculate the value at risk (VaR) from an array of Monte Carlo
 *		portfolio-value-at-Brownian-path-end samples at the given quantile
 *		probability. Internally computes the simulated returns
 *		(`stockPriceAtMaturity - initialPortfolioValue`) for each sample
 *		before taking the quantile.
 *
 *	@param	stockPricesAtMaturity		: Array of Monte Carlo portfolio values at the Brownian path end.
 *	@param	initialPortfolioValue		: The initial value of the portfolio.
 *	@param	numberOfMonteCarloIterations	: Number of Monte Carlo samples.
 *	@param	quantileProbability		: The quantile at which to measure the VaR.
 *	@return double				: Returns the VaR, which is a scalar value.
 */
double
computeValueAtRiskMonteCarlo(
	const double *  stockPricesAtMaturity,
	double          initialPortfolioValue,
	size_t          numberOfMonteCarloIterations,
	double          quantileProbability);
