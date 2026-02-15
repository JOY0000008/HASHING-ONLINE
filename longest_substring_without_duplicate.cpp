#include <iostream>
#include <string>
#include <map>
#include <algorithm>
using namespace std;

int lengthOfLongestSubstring(string s) {
    map<char, int> lastIndex;
    int maxLength = 0;
    int start = 0; // start of current substring

    for(int end = 0; end < s.size(); end++) {
        char c = s[end];

        // if character is already in current substring
        if(lastIndex.find(c) != lastIndex.end() && lastIndex[c] >= start) {
            start = lastIndex[c] + 1;
        }

        lastIndex[c] = end; // update last seen index
        maxLength = max(maxLength, end - start + 1);
    }

    return maxLength;
}

int main() {
    string s;
    cin >> s;

    cout << lengthOfLongestSubstring(s) << endl;
    return 0;
}
