#include "parser.h"

/*
Anode::Anode(const size_t& pos = 0, const u_msTc_i& it = symbol_table.end()):
pos(pos), it(it){} string Anode::name() const{ return it->first;} tokens
Anode::sub_type() const{ return it->second;} Aterminal::Aterminal(const size_t&
pos = 0, const u_msTc_i& it = symbol_table.end(), const size_t& space = 0,
u_pP&& ): Anode(pos, it), space(space){} node_type Aterminal::type() const{
return node_type::t;}
// size_t Aterminal::size() const{ return 1;}
Packed::Packed(vs_pAt&& terminal_nodes = {}, const s_pAn& last_non_terminal =
nullptr): terminal_nodes(std::move(terminal_nodes)),
last_non_terminal(last_non_terminal){} intermediate::intermediate(const vR_Tc_i&
itr, u_pP&& child = {}, u_pP&& prev = {}): itr(itr), child(std::move(child)),
prev(std::move(prev)){} Anon_terminal::Anon_terminal(const size_t& pos = 0,
const u_msTc_i& it, vu_pI&& possibilities = {}): Anode(pos, it),
possibilities(std::move(possibilities)){} node_type Anon_terminal::type() const{
return node_type::n;}
// size_t Anon_terminal::size() const{
//     size_t answer = 0;
//     for(auto& n1:possibilities[0].first) answer += n1->size();
//     return answer;
// }
// bool Anon_terminal::comparison_helper(const Anode& other) const{// Does not
rely on priority
//     // Use RTTI (dynamic_cast) to check if RHS is also a Derived class
//     if(auto otherDerived = d_ccAn_(&other)){
//         // Case: Derived < Derived
//         if(name() == otherDerived->name()){
//             auto it1 = possibilities.begin();
//             auto it2 = otherDerived->possibilities.begin();
//             while(it1 != possibilities.end()){
//                 if(it2 == otherDerived->possibilities.end()) return false;
//                 auto it3 = it1->first.begin();
//                 auto it4 = it2->first.begin();
//                 while(it3 != it1->first.end()){
//                     if(it4 == it2->first.end()) return false;
//                     if(**it3 < **it4) return true;
//                     if(**it4 < **it3) return false;
//                     ++it3;
//                     ++it4;
//                 }
//                 if(it3 == it1->first.end()) return true;
//                 ++it1;
//                 ++it2;
//             }
//             if(it1 == possibilities.end()) return true;
//         }
//         return name() < otherDerived->name();
//     }
//     // Case: Derived < Base (Fallback to Base logic or custom rules)
//     return Anode::comparison_helper(other);
// }
*/

// ostream& operator<<(ostream& os, const Earley_tuple& obj){
//     os << obj.LHS << " -> ";
//     for(size_t i=0; i<obj.pos; ++i) os << *obj.Rule->RHS[i];
//     os << "•";
//     for(size_t i=obj.pos; i<obj.Rule->RHS.size(); ++i) os <<
//     *obj.Rule->RHS[i]; return os;
// }

// string node::name() const{ return it->first;}

void Symbol::verify() const{
    using enum tokens;
    if(name.empty()){
        cerr << "malformed Symbol " << *this;
        abort();
    }
    auto its = symbol_map.find(name);
    if(its == symbol_map.end()){
        cerr << "Symbol absent in symbol_map " << *this;
        abort();
    }
    if(symbol_table[its->second] != *this){
        cerr << "symbol_map points to a different symbol " << *this << endl
         << symbol_table[its->second];
        abort();
    }
    for(auto& i:definition){
        if(i == INVALID || i >= symbol_table.size()){
            cerr << "malformed Symbol " << *this;
            abort();
        }
        // symbol_table[i].verify();
    }
    for(auto& i:LHS_rules){
        if(i == INVALID || i >= rule_table.size()){
            cerr << "malformed Symbol " << *this;
            abort();
        }
        if(rule_table[i].LHS != symbol_map[name]){
            cerr << "incorrectly matching Symbol's LHS Rule " << *this << endl
           << rule_table[i];
            abort();
        }
        //// rule_table[i].verify();
    }
    if(generating_rule == INVALID){
        if(definition.empty())
            switch(type){
            case Id: {
                if(!LHS_rules.empty() || !AST || AST->next || !AST->val ||
                        !AST->val->is_terminal() || d_ct_(AST->val.get())->type() != Id){
                    cerr << "malformed Symbol " << *this;
                    abort();
                }
                // AST->verify();
                break;
            }
            case P:
            case T:
            case F:
            case V:
            case PF: {
                if(AST){
                    cerr << "malformed Symbol " << *this;
                    abort();
                }
                break;
            }
            default: {
                cerr << "malformed Symbol " << *this;
                abort();
            }
            }
        if(type != R){
            cerr << "malformed Symbol " << *this;
            abort();
        }
        if(LHS_rules.size() != 2){
            cerr << "repitition placeholder must contain exactly 2 LHS rules "
           << *this;
            abort();
        }
        if(!rule_table[LHS_rules[0]].RHS.empty()){
            cerr << "1st LHS_rule of repitition placeholder must be empty string "
           << *this;
            abort();
        }
        if(symbol_map[name] != rule_table[LHS_rules[1]].RHS.back()){
            cerr << "Last symbol of 2nd LHS_rule of repitition placeholder must be "
                            "itself "
           << *this;
            abort();
        }
        if(AST){
            cerr << "repitition placeholder must have no AST " << *this;
            abort();
        }
    }else{
        if(generating_rule >= rule_table.size()){
            cerr << "malformed Symbol " << *this;
            abort();
        }
        if(!LHS_rules.empty()){
            cerr << "unexpected Symbol " << *this;
            abort();
        }
        switch(type){
        case R:
        case Id:
        case P: {
            cerr << "malformed Symbol " << *this;
            abort();
        }
        case T:
        case F: {
            if(rule_table[generating_rule].type() != type){
                cerr << "generating rule LHS is of different type " << *this << endl
             << rule_table[generating_rule];
                abort();
            }
            if(!definition.empty()){
                if(definition.size() != rule_table[generating_rule].RHS.size()){
                    cerr << "generating rule RHS has different size from definition "
               << *this;
                    cerr << endl << rule_table[generating_rule];
                    abort();
                }
                for(size_t i = 0; i < definition.size(); ++i){
                    if(creating_token(symbol_table[definition[i]].type) !=
                            symbol_table[rule_table[generating_rule].RHS[i]].type){
                        cerr << "generating rule's signature does not match with that of "
                                        "definition "
                 << *this;
                        cerr << endl << rule_table[generating_rule];
                        abort();
                    }
                }
            }
            break;
        }
        default: {
            if(!definition.empty() || !AST || AST->next || !AST->val ||
                    !AST->val->is_terminal() || d_ct_(AST->val.get())->type() != type){
                cerr << "malformed Symbol " << *this;
                abort();
            }
            switch(rule_table[generating_rule].type()){
            case PF: {
                if(type != PF){
                    cerr << "generating rule LHS is of different type " << *this << endl
               << rule_table[generating_rule];
                    abort();
                }
                break;
            }
            case F: {
                if(type != rF && type != dF){
                    cerr << "generating rule LHS is of different type " << *this << endl
               << rule_table[generating_rule];
                    abort();
                }
                break;
            }
            case T: {
                if(!belongs_to(type, set({C, V, rV, rT, rU, dV, dT, dU}))){
                    cerr << "generating rule LHS is of different type " << *this << endl
               << rule_table[generating_rule];
                    abort();
                }
                break;
            }
            default: {
                cerr << "malformed generating rule " << rule_table[generating_rule];
                abort();
            }
            }
        }
        }
    }
}
bool Symbol::operator!=(const Symbol& other) const{// why not just return symbol_map[*this] != symbol_map[other];
        return name != other.name || type != other.type || definition != other.definition ||
        LHS_rules != other.LHS_rules || generating_rule != other.generating_rule || *AST != *other.AST;
}
Symbol::operator string() const{
        string answer = "name " + name + " type " + enum_to_string(type) + " definition\n";
        for(auto& i:definition){
                if(i == INVALID) answer += "INVALID ";
                else if(i >= symbol_table.size()) answer += "OOB(" + to_string(i) + ") ";
                else answer += symbol_table[i].name + " ";
        }
        answer += "\nLHS_rule\n";
        for(auto& i:LHS_rules){
                if(i == INVALID) answer += "INVALID ";
                else if(i >= rule_table.size()) answer += "OOB(" + to_string(i) + ") ";
                else answer += rule_table[i];
                answer += "\n";
        }
        answer += "\ngenerating rule ";
        if(generating_rule == INVALID) answer += "INVALID ";
        else if(generating_rule >= rule_table.size()) answer += "OOB(" + to_string(generating_rule) + ") ";
        else answer += rule_table[generating_rule];
        if(!AST) answer += "\nAST absent";
        else answer += "\nAST\n" + string(*AST);
        return answer;
}

bool search_earley(const vE& S_i_j, const Earley_tuple& Et){// returns true if found
    for(auto& Et1:S_i_j) if(Et1 == Et) return true;
    return false;
}
bool search_earley(const vE& S_i_j, const Rule_ID& Rule_number, const size_t& pos){
    for(auto& Et:S_i_j) if(Et.Rule_number == Rule_number && Et.pos == pos) return true;
    return false;
}
void resolve_ambiguity(u_mUU &Up, const size_t& step, const size_t& origin,
                       const size_t& index, // CHECK ONCE
                       const size_t& prev_i, const size_t& prev_k,
                       const size_t& up_k, const vvvE& S,
                       const size_t& N){ // (ig we are doing opposite order)
    auto it = Up.find({step, origin, index});
    if(it == Up.end()) Up[{step, origin, index}] = {prev_i, prev_k, up_k};
    else{
        size_t old_priority = S[step][it->second.prev_i][it->second.up_k].priority();
        size_t new_priority = S[step][prev_i][up_k].priority();
        if(old_priority < new_priority) return;
        if(old_priority > new_priority) Up[{step, origin, index}] = {prev_i, prev_k, up_k};
        else{
            if(it->second.prev_i < prev_i) Up[{step, origin, index}] = {prev_i, prev_k, up_k};
            // We prefer rightmost derivation i.e. 2 + 3 + 4 = (2 + 3) + 4
        }
    }
}
void Predict(const Symbol_ID& LHS, vE &S_i_i, qps_ts_t &next, const size_t& i){
    for(auto& r:symbol_table[LHS].LHS_rules){
        // for(auto it=Production_Rules[LHS].begin();
        // it!=Production_Rules[LHS].end(); ++it){
        if(!search_earley(S_i_i, r, 0)){
            next.emplace(i, S_i_i.size());
            S_i_i.emplace_back(r);
        }
    }
}
void Scan(const Earley_tuple& Et, vE &S_i_plus_1_j, qps_ts_t &next,
                    const size_t& j, vs_t &Prev_i_plus_1_j, const size_t& k){
    const auto& k_new = S_i_plus_1_j.size();
    S_i_plus_1_j.emplace_back(Et.Rule_number, Et.pos + 1);
    next.emplace(j, k_new);
    if(Prev_i_plus_1_j.size() <= k_new) Prev_i_plus_1_j.resize(k_new + 1);
    Prev_i_plus_1_j[k_new] = k;
}
void Aycock(const Earley_tuple& Et, vvvE &S, qps_ts_t &next, const size_t& i,
                        const size_t& j, const size_t& k, const size_t& N, u_mUU &Up){
    const auto& k_new = S[i][j].size();
    S[i][j].emplace_back(Et.Rule_number, Et.pos + 1);
    next.emplace(j, k_new);
    resolve_ambiguity(Up, i, j, k_new, N + 1, k, 0, S, N);
}
vps_tE Completion_helper(const Symbol_ID& LHS, const vvvE& S, u_mUU &Up,
    const size_t& i, const size_t& j, const size_t& k, const size_t& N){
    vps_tE answer;
    for(size_t l = 0; l < S[j].size(); ++l){
        auto k_new = S[i][l].size();
        for(size_t m = 0; m < S[j][l].size(); ++m){
            if(S[j][l][m].next() == LHS && !search_earley(S[i][l], S[j][l][m])){
                answer.emplace_back(l, S[j][l][m]);
                ++answer.back().second.pos;
                resolve_ambiguity(Up, i, l, k_new, j, m, k, S, N);
                ++k_new;
            }
        }
    }
    return answer;
}
void Complete(const Earley_tuple& Et, vvvE &S, qps_ts_t &curr, u_mUU &Up,
    const size_t& i, const size_t& j, const size_t& k, const size_t& N){
    vps_tE to_add = Completion_helper(Et.LHS(), S, Up, i, j, k, N);
    for(auto& pEt:to_add){
        curr.emplace(pEt.first, S[i][pEt.first].size());
        S[i][pEt.first].emplace_back(std::move(pEt.second));
    }
}
vvvE Earley_algorithm(const size_t& N, const vT& input,
    const Symbol_ID& start_symbol, u_mUU &Up, vvvs_t &Prev){
    using enum tokens;
    using enum purpose;
    vvvE S(N + 1);
    Prev.resize(N + 1);
    for(size_t i = 0; i <= N; ++i){
        S[i].resize(i + 1);
        Prev[i].resize(i + 1);
    }

    // S[0][0].emplace_back("_P", find_rule("_P", {m_uR(start_symbol)}));
    for(auto& r:symbol_table[start_symbol].LHS_rules) S[0][0].emplace_back(r);
    if(S[0][0].empty()){
        cerr << "incorrect start symbol " << symbol_table[start_symbol];
        abort();
    }

    qps_ts_t next, curr;
    next.emplace(0, 0);
    for(size_t i = 0; i <= N; ++i){
        curr = std::move(next);
        next = {};
        while(!curr.empty()){
            size_t j = curr.front().first;
            size_t k = curr.front().second;
            curr.pop();
            if(S[i][j].size() <= k){
                cerr << "Earley algorithm error, states not created succesfully";
                abort();
            }
            Symbol_ID rs = S[i][j][k].next();
            if(rs == INVALID)
                Complete(S[i][j][k], S, curr, Up, i, j, k, N); // End of string
            else switch(symbol_table[rs].purpose()){
                case r:
                    Aycock(S[i][j][k], S, next, i, j, k, N, Up);// Nullable non-terminal(repitition placeholder)
                case n:{// Non-nullable non-terminal
                    Predict(rs, S[i][i], curr, i);
                    break;
                }
                case t:
                case s:
                case s_s:{// Terminal(including short term/formula and their schema)
                    if(input[i].name() == symbol_table[rs].name)
                        Scan(S[i][j][k], S[i + 1][j], next, j, Prev[i + 1][j], k);
                    break;
                }
                default:{
                    cerr << "unexpected grammar symbol " << symbol_table[rs];
                    abort();
                }
            }
        }
    }
    return S;
}
u_pL reverse_list(u_pL curr){
    u_pL prev = nullptr;
    while(curr){
        u_pL Next = std::move(curr->next);
        curr->next = std::move(prev);
        prev = std::move(curr);
        curr = std::move(Next);
    }
    return prev;
}
u_pL create_list(size_t step, const size_t& origin, size_t index,
                 const size_t& N, const vvvE& S, const vT& input,
                 const u_mUU& Up, const vvvs_t& Prev){
    using enum purpose;
    node *curr = create_node(step, origin, index, N, S, input, Up, Prev);
    if(!curr) return nullptr;
    Up_helper next_up;
    if(curr->is_terminal()) next_up = {step - 1, origin, Prev[step - 1][origin][index]};
    else{
        auto temp = Up.at({step - 1, origin, index});
        next_up = {temp.prev_i + 1, origin, temp.prev_k};
        if(next_up.prev_i == N + 2) next_up.prev_i = step; // For null productions
    }
    u_pL next = create_list(next_up.prev_i, next_up.prev_k, next_up.up_k, N, S, input, Up, Prev);
    return make_unique<List>(curr, std::move(next));

    // while(curr && curr->type() == t){
    //     terminal_nodes.push_back(dynamic_pointer_cast<Aterminal>(std::move(curr)));
    //     --step;
    //     index = Prev[step][origin][index];
    //     curr = create_node(step, origin, index, visited, S, input, Up, Prev,
    //     Nullable);
    // }
    // if(!curr) return make_unique<Packed>(std::move(terminal_nodes));
    // return make_unique<Packed>(std::move(terminal_nodes),
    // dynamic_pointer_cast<Anon_terminal>(curr));
}
node *create_node(const size_t& step, const size_t& origin, const size_t& index, const size_t& N, const vvvE& S,
    const vT& input, const u_mUU& Up, const vvvs_t& Prev){
    using enum tokens;
    using enum purpose;
    if(!step) return nullptr; // Left end of input string
    const Earley_tuple& Et = S[step - 1][origin][index];
    if(!Et.pos) return nullptr; // Left end of preoduction rule
    if(belongs_to(symbol_table[Et.prev()].purpose(), set({t, s, s_s})))
        return new terminal(Et.prev(), input[step - 1].space);// symbol just before dot is terminal

    auto temp = Up.at({step - 1, origin, index}); // It is guaranteed to succeed
    u_pL l1 = create_list(step, temp.prev_i, temp.up_k, N, S, input, Up, Prev);
    u_pL l2 = reverse_list(std::move(l1));
    return new non_terminal(Et.Rule_number, std::move(l2));
    // vu_pI possibilities;
    // for(auto& up:Up[step - 1][origin][index]){
    //     u_pP child = create_list(step, up.prev_i, up.up_k, visited, S, input,
    //     Up, Prev, Nullable); u_pP prev = create_list(up.prev_i, origin,
    //     up.prev_k, visited, S, input, Up, Prev, Nullable); auto itr = S[step -
    //     1][up.prev_i][up.up_k].Rule; possibilities.emplace_back(itr,
    //     std::move(child), std::move(prev));
    // }
    // auto itn = Nullable.find({step - 1, origin, index});
    // if(itn != Nullable.end()){
    //     u_pP prev = create_list(step, origin, itn->second, visited, S, input,
    //     Up, Prev, Nullable); auto itr = S[step -
    //     1][origin][index].Rule->RHS[S[step - 1][origin][index].pos];
    //     possibilities.emplace_back(itr, nullptr, prev);
    // }
    // s_pA curr = make_shared<Anon_terminal>(step - 1, Et.Rule->symbol_it);
}
node *parser(const vT& input, const Symbol_ID& start_symbol){
    size_t N = input.size();
    u_mUU Up;
    vvvs_t Prev;
    vvvE S = Earley_algorithm(N, input, start_symbol, Up, Prev);
    if(S[N][0].empty()){
        cerr << "failed to parse";
        for(auto& s:input)
        cerr << " " << s;
        abort();
    }
    if(S[N][0].size() > 1){
        cerr << "Earley Algorithm error multiple start production rules";
        abort();
    }
    for(size_t i=0; i<=N; ++i) for(size_t j=0; j<=i; ++j) Prev[i][j].resize(S[i][j].size());
    // Just resizing to ensure no segmentation fault because of invalid position
    // access It is guaranteed that it will never decrease size
    return create_node(N, 0, 0, N, S, input, Up, Prev);
}

// void verify_list(const u_pL& input){
//     if(!input) return;
//     if(!input->val){
//         cerr << "linked list points to nullptr node";
//         abort();
//     }
//     verify_list(input->next);
//     verify_node(input->val.get());
// }
// void verify_node(node* input){
//     using enum purpose;
//     using enum tokens;
//     if(!input) return;
//     // switch(input->sub_type()){
//     //     // case R: break;
//     //     case R: case ST: case LT: case SF: case LF:{
//     //         if(input->type() == t){
//     //             cerr << "terminal node type has subtype " <<
//     print(input->sub_type());
//     //             abort();
//     //         }
//     //         break;
//     //     }
//     //     default:{
//     //         if(input->type() == n){
//     //             cerr << "non-terminal node type has subtype " <<
//     print(input->sub_type());
//     //             abort();
//     //         }
//     //     }
//     // }
//     if(input->sub_type() == id && input->type() == n){
//         cerr << "non-terminal node has subtype identifier";
//         abort();
//     }
//     if(input->type() == t && input->sub_type() != id){
//         cerr << "terminal node has subtype " << print_enum(input->type());
//         abort();
//     }
//     if(input->type() == n){
//         non_terminal* n1 = d_cn_(input);
//         if(!n1->definition && n1->sub_type() != R){
//             cerr << "definition of non-terminal which is not repitition
//             placeholder cant be empty"; abort();
//         }
//         verify_list(n1->definition);
//         switch(n1->sub_type()){
//             case R:{
//                 if(!n1->definition) break;
//                 node* n2 = n1->definition->end()->val.get();
//                 if(n2->type() != n){
//                     cerr << "end of definition of repitition placeholder must
//                     be a non-terminal node"; abort();
//                 }
//                 if(d_cn_(n2)->itr != n1->itr){
//                     cerr << "end of definition of repitition placeholder is
//                     not same repitition placeholder"; abort();
//                 }
//             }
//             case ST: case SF: case PF: case LT: case LF: break;
//             default:{
//                 if(n1->definition->next){
//                     cerr << "non_terminal node subtype " <<
//                     print_enum(n1->sub_type()) << " has long definition";
//                     abort();
//                 }
//             }
//         }
//         switch(n1->sub_type()){
//             case ST: case SF: case PF: case R: case LT: case LF: break;
//             default:{
//                 node* n2 = n1->definition->val.get();
//                 switch(n2->sub_type()){
//                     case id: break;
//                     case rV: case dV: if(n1->sub_type() == V) break;
//                     default:{
//                         cerr << "non-terminal node of sub_type " <<
//                         print_enum(n1->sub_type()); cerr << " stores a
//                         non-terminal node of sub_type " <<
//                         print_enum(n2->sub_type()); abort();
//                     }
//                 }
//             }
//         }
//     }
// }
