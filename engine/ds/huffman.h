// huffman.h - the shortest code for a text. The radio level checks your bits with it.
//
// Letters used often get short codes, rare letters get long ones. Build it by
// always joining the two lightest trees, taken from a min-heap.
#pragma once
#include "heap.h"
#include "str.h"

class Huffman {
public:
    struct Node { int letter, weight, left, right; };   // left/right are indexes, -1 = none

private:
    struct Light { int weight, node; bool operator<(const Light& o) const { return weight != o.weight ? weight < o.weight : node < o.node; } };

    void assign(int n, const Str& code) {
        if (nodes[n].left < 0) { codes[nodes[n].letter] = code.empty() ? Str("0") : code; return; }
        assign(nodes[n].left, code + "0");
        assign(nodes[n].right, code + "1");
    }
    void build(const int* weight) {
        nodes.clear();
        for (int i = 0; i < 256; i++) codes[i] = Str();
        MinHeap<Light> light;
        for (int i = 0; i < 256; i++)
            if (weight[i]) { nodes.push(Node{i, weight[i], -1, -1}); light.push(Light{weight[i], nodes.size() - 1}); }
        while (light.size() > 1) {
            Light a = light.pop(), b = light.pop();
            nodes.push(Node{-1, a.weight + b.weight, a.node, b.node});
            light.push(Light{a.weight + b.weight, nodes.size() - 1});
        }
        root = light.empty() ? -1 : light.pop().node;
        if (root >= 0) assign(root, Str());
    }

public:
    Vec<Node> nodes;
    Str codes[256];
    int root = -1;
    int bitsIn = 0, bitsOut = 0;

    // Output: letter counts, then the bits, written 6 at a time with URL-safe letters.
    Str pack(const Str& in) {
        int weight[256] = {0};
        for (int i = 0; i < in.size(); i++) weight[(unsigned char)in[i]]++;
        build(weight);
        Str out = text(in.size(), ".");
        for (int i = 0; i < 256; i++) if (weight[i]) out += text(i, "-", weight[i], ".");
        out += "_";
        int bits = 0, held = 0;
        bitsIn = in.size() * 8;
        bitsOut = 0;
        for (int i = 0; i < in.size(); i++) {
            const Str& code = codes[(unsigned char)in[i]];
            bitsOut += code.size();
            for (int k = 0; k < code.size(); k++) {
                bits = bits * 2 + (code[k] - '0');
                if (++held == 6) { out += alphabet()[bits]; bits = held = 0; }
            }
        }
        if (held) out += alphabet()[bits << (6 - held)];
        return out;
    }
    Str unpack(const Str& in) {
        int at = 0, weight[256] = {0};
        int total = number(in, at);
        while (at < in.size() && in[at] != '_') {
            int letter = number(in, at);            // stops after '-' or '.'
            int w = number(in, at);
            if (letter >= 0 && letter < 256) weight[letter] = w;
        }
        at++;
        long long sum = 0;
        for (int i = 0; i < 256; i++) { if (weight[i] < 0) return Str(); sum += weight[i]; }
        if (sum != total || total <= 0 || total > 200000) return Str();   // damaged text
        build(weight);
        Str out;
        int n = root;
        for (; at < in.size() && out.size() < total; at++) {
            const char* p = strchr(alphabet(), in[at]);
            if (!p) return Str();
            int six = (int)(p - alphabet());
            for (int k = 5; k >= 0 && out.size() < total; k--) {
                if (nodes[n].left >= 0) n = (six >> k & 1) ? nodes[n].right : nodes[n].left;
                if (nodes[n].left < 0) { out += (char)nodes[n].letter; n = root; }
            }
        }
        return out.size() == total ? out : Str();
    }

private:
    static const char* alphabet() { return "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-~"; }
    static int number(const Str& s, int& at) {
        int n = 0;
        while (at < s.size() && s[at] >= '0' && s[at] <= '9' && n < 100000000) n = n * 10 + (s[at++] - '0');
        if (at < s.size() && s[at] != '_') at++;
        return n;
    }
};
