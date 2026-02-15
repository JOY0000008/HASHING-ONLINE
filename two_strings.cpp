/*

You are given two strings s1 and s2.

You must determine whether they share at least one common substring.

⚠ Important:

A substring can be as small as one character

Strings contain only lowercase letters a–z

Return:

"YES" → if they share a common substring

"NO" → otherwise

*/


#include <iostream>
#include <unordered_map>
using namespace std;

string twoStrings(string s1, string s2) {
    
    unordered_map<char, bool> mp;
    
    // Store characters of s1
    for(char c : s1)
    {
        mp[c] = true;
    }
    
    // Check if any character of s2 exists in map
    for(char c : s2)
    {
        if(mp.find(c) != mp.end())
        {
            return "YES";
        }
    }
    
    return "NO";
}

int main() {
    int t;
    cin >> t;
    
    while(t--) {
        string s1, s2;
        cin >> s1 >> s2;
        
        cout << twoStrings(s1, s2) << endl;
    }
}
