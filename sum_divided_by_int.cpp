/*
Problem Statement

Ringo loves the integer 200.

Given a sequence of N positive integers:
A = [A1, A2, ..., AN]

Your task is to find the number of pairs of integers (i, j) that satisfy all of the following conditions:

1 <= i < j <= N

Ai - Aj is a multiple of 200

Input

The first line contains an integer N — the number of elements in the sequence.
The second line contains N positive integers A1, A2, ..., AN.

Output

Print a single integer — the number of pairs (i, j) satisfying the conditions.

Constraints

1 <= N <= 200000
1 <= Ai <= 1000000000

*/
#include <iostream>
#include <vector>
#include <map>
using namespace std;

int main() {
    int n;
    cin >> n;
    vector<int> A(n);
    map<int, long long> remainderCount;

    for(int i = 0; i < n; i++) {
        cin >> A[i];
        int r = A[i] % 200;      // remainder modulo 200
        remainderCount[r]++;      // count frequency of this remainder
    }

    long long totalPairs = 0;

    for(auto &p : remainderCount) {
        long long freq = p.second;
        totalPairs += freq * (freq - 1) / 2;   // C(freq, 2) pairs
    }

    cout << totalPairs << endl;
}
/*
Step-by-Step Algorithm

Initialize a map<int,int> to count remainders.

Loop through the array A:

Compute r = Ai % 200

Increment map[r]

For each remainder r in the map:

Let freq = map[r]

The number of pairs for this remainder is freq * (freq - 1) / 2

Sum over all remainders to get the total number of pairs.
*/