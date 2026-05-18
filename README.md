# Order Book Matching Engine
This orderbook implements a price-time priority scheme, supporting limit and market orders, cancellations, and modifications with FIFO matching. 
The market dataset used was provided by [LOBSTER](https://data.lobsterdata.com/). This is a paid data service but they provided a handful of sample
trading activity from the year of 2012. I decided to utilize this free service and test my orderbook implementation on a full NASDAQ MSFT trading day 
that consisted of 628k LOBSTER events, which achieved a 71% L1 alignment. 

## Issue's with LOBSTER
LOBSTER generates a 'message' and 'orderbook' csv file for each active trading day of the selected sticker. The message file begin's at start of day, when
the NASDAQ and stock market in a whole begins to operate and execute orders. The problem arises with the orderbook file which contains the evolution of the
limit order book up to the requested number of levels. This means that the orderbook already essentially has a state of orders before market open which
aren't provided. One way I tried to combat this issue was copying the intial state of the orderbook, but that didn't work as the book has numerous amounts
of levels for both the bid and ask. This caused orderbook drift when i tried to test for alignment, specifically L2 alignment. Therfore, I settled on just
testing best bid and ask. 

## How to run

```
cd build
make

```
There will be an ./Orderbook executable to actual run the replay and there will be some regression GoogleTests ./orderbook_tests. 
In order to run the executable, you need to download the [sample dataset](https://data.lobsterdata.com/info/DataSamples.php) for any ticker.

```
./Orderbook [message file] [orderbook file]

```
