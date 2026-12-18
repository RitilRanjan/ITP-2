#define RUN_TESTS
#include "../main.cpp"
#include <iostream>

using namespace std;

int main() {
  // 1. Precompute foundational symbols and rules
  precompute();

  cout << "Precompute done. Symbol table size: " << symbol_table.size() << "\n";

  // 2. Create a variable type symbol 'x'
  symbol_map["x"] = symbol_table.size();
  symbol_table.emplace_back("x", tokens::V);

  // 3. Create an identifier type symbol '='
  symbol_map["="] = symbol_table.size();
  symbol_table.emplace_back("=", tokens::Id);

  // 4. Add a production rule 'F -> T = T'
  vS_ID rhs = {T_id, symbol_map["="], T_id};
  rule_table.emplace_back(F_id, std::move(rhs));
  Rule_ID new_rule_id = rule_table.size() - 1;
  symbol_table[F_id].LHS_rules.push_back(new_rule_id);

  cout << "Added rule F -> T = T with Rule_ID: " << new_rule_id << "\n";

  // 5. Parse the expression '∀x x=x'
  string expr = "∀ x x = x";
  cout << "Lexing expression: " << expr << "\n";
  vT tokens = lexer(expr, false);

  cout << "Tokens generated: ";
  for (const auto &t : tokens) {
    cout << t.name() << " ";
  }
  cout << "\n";

  cout << "Parsing expression...\n";
  // We parse against P_id or F_id? The expression is a formula (∀ x F), so it
  // can match F, which then matches P (P -> F). Let's use P_id as start symbol.
  node *ast = parser(tokens, P_id);

  if (ast) {
    cout << "Parsed successfully!\n";
  } else {
    cout << "Parse failed.\n";
  }

  return 0;
}
