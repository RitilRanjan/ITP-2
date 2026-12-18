#pragma once
#include "lexer.h"
#include "AST_manipulation.h"

Symbol::Symbol(Symbol &&) noexcept = default;
Symbol &Symbol::operator=(Symbol &&) noexcept = default;
Symbol::~Symbol() = default;

u_msS_ID symbol_map;
vS_ID symbols_offset;
vR_ID rules_offset;
Symbol_ID P_id = 0, T_id = 1, V_id = 2, F_id = 3, PF_id = 4;
vS symbol_table;
vP_R rule_table;

/*
bool type1id(const string& str){// is a sequence of letters, numbers and
underscores? for(auto& c:str) if(!type1(c)) return false; return true;
}
bool type2id(const string& str){// is a single unicode character?
    if(str.empty()) return false;
    uc firstByte = s_cuc(str[0]);// Get the very first byte to determine the
expected character byte-length size_t expectedLength = 0;
    // Determine sequence length using standard UTF-8 prefix patterns

    if((firstByte & 0x80) == 0x00) expectedLength = 1;// Standard ASCII range:
0xxxxxxx else if((firstByte & 0xE0) == 0xC0) expectedLength = 2;// 110xxxxx
10xxxxxx else if((firstByte & 0xF0) == 0xE0) expectedLength = 3;// 1110xxxx
10xxxxxx 10xxxxxx else if((firstByte & 0xF8) == 0xF0) expectedLength = 4;//
11110xxx 10xxxxxx 10xxxxxx 10xxxxxx else return false;// Invalid UTF-8 leading
byte configuration if(str.length() != expectedLength) return false;

    // Validate that all subsequent continuation bytes match the 10xxxxxx
pattern for(size_t i=1; i<expectedLength; ++i){ uc byte = s_cuc(str[i]);
        if((byte & 0xC0) != 0x80) return false;// Malformed continuation byte
detected
    }
    return true;
}
*/

Production_Rule::operator string() const {
  string answer;
  for (auto &i : RHS) {
    if (i == INVALID)
      answer += "INVALID ";
    else if (i >= symbol_table.size())
      answer += "OOB(" + to_string(i) + ") ";
    else
      answer += symbol_table[i].name + " ";
  }
  return answer;
}
void Production_Rule::verify() const {
  if (LHS == INVALID) {
    cerr << "invalid LHS " << *this << endl
         << "priority " << priority << " owner symbol " << owner_symbol;
    abort();
  }
  if (LHS >= symbol_table.size()) {
    cerr << "LHS OOB(" << LHS << ") " << *this << endl
         << "priority " << priority << " owner symbol " << owner_symbol;
    abort();
  }
  // symbol().verify();
  for (auto &i : RHS) {
    if (i == INVALID || i >= symbol_table.size()) {
      cerr << "malformed Symbol " << *this << endl
           << "priority " << priority << " owner symbol " << owner_symbol;
      cerr << " LHS " << LHS;
      abort();
    }
    // symbol_table[i].verify();
  }
}

ostream &operator<<(ostream &os, const Token &obj) {
  os << string(obj.space, ' ') << obj.name();
  return os;
}

vT Token_recogniser(
    const vpss_t &tokens,
    const bool &will_not_parse) { // will_not_parse = true only when naming long
                                  // terms and formulae
  using enum tokens;
  using enum purpose;
  vT answer;
  for (auto &token : tokens) {
    auto it = symbol_map.find(token.first);
    if (it == symbol_map.end()) {
      if (!will_not_parse) {
        cerr << "unrecognised token " << token.first;
        abort();
      } else {
        symbol_map[token.first] = symbol_table.size();
        symbol_table.emplace_back(token.first, tokens::Id);
        answer.emplace_back(symbol_table.size() - 1, token.second);
      }
    } else
      switch (symbol_table[it->second].purpose()) {
      case n: {
        cerr << "non-terminal grammar symbol not allowed " << token.first;
        abort();
      }
      case l: {
        cerr << "long term/formula name not allowed " << token.first;
        abort();
      }
      case l_s: {
        cerr << "long term/formula schema name not allowed " << token.first;
        abort();
      }
      }
    answer.emplace_back(it->second, token.second);
  }
  return answer;
}
vT lexer(const string &str,
         const bool &will_not_parse) { // will_not_parse = true only when naming
                                       // long terms and formulae
  vpss_t answer;
  string curr;
  size_t space;
  for (size_t i = 0; i < str.size(); ++i) {
    const char &c = str[i];
    if (c == ' ') {
      if (!curr.empty()) {
        answer.emplace_back(curr, space);
        curr = "";
        space = 1;
      } else
        ++space;
    } else if (type1(c))
      curr += c;
    else {
      if (!curr.empty()) {
        answer.emplace_back(curr, space);
        curr = "";
        space = 0;
      }

      size_t expectedLength =
          0; // Determine sequence length using standard UTF-8 prefix patterns
      if ((c & 0x80) == 0x00)
        expectedLength = 1; // Standard ASCII range: 0xxxxxxx
      else if ((c & 0xE0) == 0xC0)
        expectedLength = 2; // 110xxxxx 10xxxxxx
      else if ((c & 0xF0) == 0xE0)
        expectedLength = 3; // 1110xxxx 10xxxxxx 10xxxxxx
      else if ((c & 0xF8) == 0xF0)
        expectedLength = 4; // 11110xxx 10xxxxxx 10xxxxxx 10xxxxxx
      else {
        cerr << "Invalid UTF-8 leading byte configuration " << c
             << " at position " << i << endl
             << "full string: " << str;
        abort();
      }

      // Validate that all subsequent continuation bytes match the 10xxxxxx
      // pattern
      curr += str[i];
      for (size_t j = 1; j < expectedLength; ++j) {
        ++i;
        if ((str[i] & 0xC0) != 0x80) {
          cerr << "Malformed continuation byte detected " << c
               << " at position " << i << endl
               << "full string: " << str;
          abort();
        }
        curr += str[i];
      }

      answer.emplace_back(curr, space);
      curr = "";
      space = 0;
    }
  }
  return Token_recogniser(answer, will_not_parse);
}
string tokens_to_string(const vT &tokens) { // reverse of lexer
  string answer;
  for (auto &token : tokens) {
    for (size_t i = 0; i < token.space; ++i)
      answer += " ";
    answer += token.name();
  }
  return answer;
}
vs split(const string &input,
         const char &ch) { // split by a particular character(like python)
  vs answer;
  string curr;
  for (auto &c : input) {
    if (c == ch && !curr.empty()) {
      answer.push_back(curr);
      curr = "";
    }
    if (c != ch)
      curr += c;
  }
  return answer;
}
void initialise_production_rules(
    const string &RHS, const Symbol_ID &curr_ID) { // Called when program starts
  vs input;
  string curr;
  for (auto &c : RHS) {
    if (c == ' ')
      continue;
    if (c != '|')
      curr += c;
    else {
      input.push_back(curr);
      curr = "";
    }
  }
  for (auto &str : input) {
    vS_ID temp1;
    for (auto &token : split(str))
      temp1.emplace_back(symbol_map[token]);
    symbol_table[curr_ID].LHS_rules.emplace_back(
        rule_table.size()); // CHECK ONCE
    rule_table.emplace_back(curr_ID, std::move(temp1));
  }
}

// bool rule_symbol::operator==(const rule_symbol& other) const{ return name()
// == other.name();} ostream& operator<<(ostream& os, const rule_symbol& obj){
//     os << obj.name();
//     return;
// }
// bool rule_less_than(const vS_ID& first, const vS_ID& second){
//     auto it1 = first.begin();
//     auto it2 = second.begin();
//     while(it1 != first.end() && it2 != second.end()){
//         if(**it1 < **it2) return true;
//         if(**it2 < **it1) return false;
//         ++it1;
//         ++it2;
//     }
//     if(it2 == second.end()) return false;
//     return true;
// }
// bool rule_same_as(const vR_ID& first, const vR_ID& second){
//     return !rule_less_than(first, second) && !rule_less_than(second, first);
// }
// bool operator<(const Production_Rule& first, const Production_Rule& second){
// return rule_less_than(first.RHS, second.RHS);} bool
// Production_Rule::operator==(const vs& input) const{
//     if(input.size() != RHS.size()) return false;
//     for(size_t i=0; i<input.size(); ++i) if(input[i] !=
//     env.back().rules[RHS[i]]) return false; return true;
// }
u_ms_tT remove_repitition_placeholder(vT &tokens) { // CHECK ONCE; while reinserting in
                                            // AST, insert from left to right
  using enum tokens;
  u_ms_tT answer;
  size_t curr = 0;
  for (size_t i = 0; i < tokens.size(); ++i) {
    tokens[curr] = tokens[i];
    if (tokens[i].type() == R)
      answer.emplace(i, tokens[i]);
    else
      ++curr;
  }
  tokens.resize(curr);
  return answer;
}
