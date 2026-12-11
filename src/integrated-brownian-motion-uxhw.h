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

/**
 *	@brief	Calculate the call option payoff based on the given portfolio
 *		value at the Brownian path end and strike price, using UxHw
 *		distributional arithmetic.
 *
 *	@param	stockPriceAtMaturity	: The portfolio value at the Brownian path end.
 *	@param	strikePrice		: The strike price of the asset.
 *	@return double			: Returns the call option payoff.
 */
double
callOptionPayoffUxHw(double stockPriceAtMaturity, double strikePrice);

/**
 *	@brief	Calculate the put option payoff based on the given portfolio
 *		value at the Brownian path end and strike price, using UxHw
 *		distributional arithmetic.
 *
 *	@param	stockPriceAtMaturity	: The portfolio value at the Brownian path end.
 *	@param	strikePrice		: The strike price of the asset.
 *	@return	double			: Returns the put option payoff.
 */
double
putOptionPayoffUxHw(double stockPriceAtMaturity, double strikePrice);

/**
 *	@brief	Calculate the value at risk (VaR) based on the given portfolio
 *		value at the Brownian path end, the quantile probability, and the
 *		initial portfolio value, using UxHw distributional arithmetic.
 *
 *	@param	stockPriceAtMaturity	: The portfolio value at the Brownian path end.
 *	@param	quantileProbability	: The quantile at which to measure the VaR.
 *	@param	initialPortfolioValue	: The initial value of the portfolio.
 *	@return double			: Returns the VaR, which is a scalar value.
 */
double
computeValueAtRiskUxHw(double stockPriceAtMaturity, double quantileProbability, double initialPortfolioValue);
