# Polyphonic Pitch Detection for Guitar
## For use on unprocessed electric guitar signals
### Intended to be accurate and reliable, but not fast
#### For the purpose of enabling patent-pending @hand technology

Like most such things, we start with an FFT or two.
The idea is for each peak, we generate an estimate of how likely it is to be a 1st 2nd 3rd etc harmonic, based on the other peaks. I.e. we check whether the other peaks we would expect are present to support the hypothesis. Then once we have all those estimates, we look at the peaks that we can most unambiguously trace to a single fundamental. And then for all the harmonics of that note, we reduce the estimated probability that they belong to any other fundamental (based also on their amplitude, a super high peak should be considered more likely to belong to multiple fundamentals). And then we repeat the process for the next least ambiguous harmonic until we’ve accounted for everything. Some peaks are of course going to just be noise and remain unaccounted for.
