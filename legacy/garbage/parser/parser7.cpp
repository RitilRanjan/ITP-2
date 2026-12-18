#include "parser.h"

Anode::Anode(const ui& pos = 0, const u_msTc_i& it = symbol_table.end()): pos(pos), it(it){}
string Anode::name() const{ return it->first;}
tokens Anode::sub_type() const{ return it->second;}
Aterminal::Aterminal(const ui& pos = 0, const u_msTc_i& it = symbol_table.end(), const ui& space = 0, u_pP&& ):
    Anode(pos, it), space(space){}
node_type Aterminal::type() const{ return node_type::t;}
// ui Aterminal::size() const{ return 1;}
Packed::Packed(vs_pAt&& terminal_nodes = {}, const s_pAn& last_non_terminal = nullptr):
    terminal_nodes(std::move(terminal_nodes)), last_non_terminal(last_non_terminal){}
intermediate::intermediate(const vR_Tc_i& itr, u_pP&& child = {}, u_pP&& prev = {}):
    itr(itr), child(std::move(child)), prev(std::move(prev)){}
Anon_terminal::Anon_terminal(const ui& pos = 0, const u_msTc_i& it, vu_pI&& possibilities = {}):
    Anode(pos, it), possibilities(std::move(possibilities)){}
node_type Anon_terminal::type() const{ return node_type::n;}
// ui Anon_terminal::size() const{
//     ui answer = 0;
//     for(auto& n1:possibilities[0].first) answer += n1->size();
//     return answer;
// }
// bool Anon_terminal::comparison_helper(const Anode& other) const{// Does not rely on priority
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


ostream& operator<<(ostream& os, const Earley_tuple& obj){
    os << obj.LHS << " -> ";
    for(ui i=0; i<obj.pos; ++i) os << *obj.Rule->RHS[i];
    os << "•";
    for(ui i=obj.pos; i<obj.Rule->RHS.size(); ++i) os << *obj.Rule->RHS[i];
    return os;
}
rule_symbol* Earley_tuple::next() const{
    using enum tokens;
    using enum node_type;
    if(pos == Rule->RHS.size()) return nullptr;
    return Rule->RHS[pos].get();
    // if(RHS->first[pos]->type() == n) return 'n';
    // if(belongs_to(RHS[pos], set({"_C", "_V", "_PV", "_rV", "_rT", "_rU", "_rF", "_dV", "_dT", "_dU",
    //     "_dF", "_id", "_ST", "_SF", "_PF", "_LT", "_LF"}))) return 'n';// "_R" not present
    // auto it = symbol_table.find(RHS[pos]);
    // if(it == symbol_table.end()){
    //     cerr << "unrecognised symbol " << RHS[pos];
    //     abort();
    // }
    // if(it->second == tokens::R) return 'n';
    // auto r1 = d_cRT_(RHS[pos].get());
    // if(r1->sub_type() == R) return 'r';
    // return 't';
}

// vu_pR copy_rule(const vu_pR& input){
//     vu_pR answer;
//     for(auto& rule:input) answer.emplace_back(m_uR(rule));
//     return answer;
// }
bool search_earley(const vE& S_i_j, const Earley_tuple& Et){// returns true if found
    for(auto& Et1:S_i_j) if(Et1 == Et) return true;
    return false;
}
bool search_earley(const vE& S_i_j, const string& LHS, const vR_Tc_i& Rule, const ui& pos = 0){
    for(auto& Et:S_i_j) if(Et.LHS == LHS && Et.Rule == Rule && Et.pos == pos) return true;
    return false;
}
void Predict(const string& LHS, vE& S_i_i, qpuiui& next, const ui& i){
    for(auto it=Production_Rules[LHS].begin(); it!=Production_Rules[LHS].end(); ++it){
        if(!search_earley(S_i_i, LHS, it)){
            S_i_i.emplace_back(LHS, it);
            next.emplace(i, S_i_i.size() - 1);
        }
    }
}
void Scan(const Earley_tuple& Et, vE& S_i_plus_1_j, qpuiui& next, const ui& j, vui& Prev_i_plus_1_j, const ui& k){
    // if(!search_earley(S_i_plus_1_j, Et.LHS, Et.RHS, Et.pos + 1)){
    S_i_plus_1_j.emplace_back(Et.LHS, Et.Rule, Et.pos + 1);
    const auto& k_new = S_i_plus_1_j.size() - 1;
    next.emplace(j, k_new);
    if(Prev_i_plus_1_j.size() <= k_new) Prev_i_plus_1_j.resize(k_new + 1);
    Prev_i_plus_1_j[k_new] = k;
    // }
}
ui Aycock(const Earley_tuple& Et, vE& S_i_j, qpuiui& next, const ui& j, const ui& k){
    S_i_j.emplace_back(Et.LHS, Et.Rule, Et.pos + 1);
    const auto& k_new = S_i_j.size() - 1;
    next.emplace(j, k_new);
    return k_new;
    // if(Nullable_i_j.size() <= k_new) Nullable_i_j.resize(k_new + 1);
    // Nullable_i_j[k_new] = k;
}
vpuiE Completion_helper(const string& LHS, const vvE& S_j, vvvU& Up_i, const vvE& S_i, const ui& j, const ui& k){
    vpuiE answer;
    //for(const auto& Et:S[j]) if(Et.RHS->first[Et.pos]->name() == LHS){
    // for(ui l=0; l<S_j.size(); ++l) for(const auto& Et:S_j[l]) if(Et.next() && Et.next()->name() == LHS){
    for(ui l=0; l<S_j.size(); ++l){
        auto k_new = S_i[l].size();
        for(ui m=0; m<S_j[l].size(); ++m){
            if(S_j[l][m].next() && S_j[l][m].next()->name() == LHS && !search_earley(S_i[l], S_j[l][m])){
                answer.emplace_back(l, S_j[l][m]);
                ++answer.back().second.pos;
                if(Up_i[l].size() <= k_new) Up_i[l].resize(k_new + 1);
                Up_i[l][k_new].emplace_back(j, m, k);
                ++k_new;
            }
        }
    }
    return answer;
}
void Complete(const Earley_tuple& Et, vvE& S_i, const vvE& S_j, qpuiui& next, vvvU& Up_i, const ui& j, const ui& k){
    vpuiE to_add = Completion_helper(Et.LHS, S_j, Up_i, S_i, j, k);
    for(auto& pEt:to_add){
        next.emplace(pEt.first, S_i[pEt.first].size());
        S_i[pEt.first].emplace_back(std::move(pEt.second));
    }
}
vvvE Earley_algorithm(const ui& N, const vS& input, const string& start_symbol, vvvvU& Up, vvvui& Prev, u_mUui& Nullable){
    using enum node_type;
    using enum tokens;
    // Anode* answer;
    // if(start_symbol == "_T") answer = new Anon_terminal();
    // else if(start_symbol == "_F") answer = new Anon_terminal();
    // else if(start_symbol == "_PF") answer = new Aterminal();
    // else{
    //     cerr << "wrong start symbol " << start_symbol;
    //     abort();
    // }
    vvvE S(N + 1);
    Up.resize(N + 1);
    Prev.resize(N + 1);
    // Nullable.resize(N + 1);
    for(ui i=0; i<=N; ++i){
        S[i].resize(i + 1);
        Prev[i].resize(i + 1);
        Up[i].resize(i + 1);
        // Nullable[i].resize(i + 1);
    }

    // S[0].emplace_back(Earley_tuple("_P", {m_uR(*create_symbol(start_symbol))}, 0, 0));
    S[0][0].emplace_back("_P", find_rule("_P", {m_uR(start_symbol)}));
    qpuiui next, curr;
    next.emplace(0, 0);
    for(ui i=0; i<=N; ++i){
        curr = std::move(next);
        next = {};
        while(!curr.empty()){
            ui j = curr.front().first;
            ui k = curr.front().second;
            curr.pop();
            if(S[i][j].size() <= k){
                cerr << "Earley algorithm error, states not created succesfully";
                abort();
            }
            rule_symbol* rs = S[i][j][k].next();
            if(!rs) Complete(S[i][j][k], S[i], S[j], next, Up[i], j, k);// End of string
            else switch(rs->type()){
                case n:{// Non-nullable non-terminal
                    Predict(S[i][j][k].LHS, S[i][i], next, i);
                    break;
                }
                default:{
                    if(d_cRT_(rs)->sub_type() == R){// Nullable non-terminal
                    Nullable[{i, j, Aycock(S[i][j][k], S[i][j], next, j, k)}] = k;
                    Predict(S[i][j][k].LHS, S[i][j], next, i); 
                    }else if(input[i].name == rs->name()) Scan(S[i][j][k], S[i+1][j], next, j, Prev[i+1][j], k);// Terminal
                }
            }
        }
    }

    // bool answer_found = false;
    // for(auto& Et:S[N]){
    //     if(Et.LHS == "_P" && Et.RHS->first.size() == 1 && Et.RHS->first[0]->name() == start_symbol &&
    //         Et.pos == 1 && Et.origin == 0){
    //         answer_found = true;
    //         break;
    //     }
    // }
    // if(!answer_found){
    //     cerr << "failed to parse";
    //     abort();
    // }
    return S;
}
u_pP create_Packed(ui step, const ui& origin, ui index, u_mUs_pA& memo,
    const vvvE& S, const vS& input, const vvvvU& Up, const vvvui& Prev, const u_mUui& Nullable){
    vs_pAt terminal_nodes;
    using enum node_type;
    s_pA curr = DFS(step, origin, index, memo, S, input, Up, Prev, Nullable);
    while(curr && curr->type() == t){
        terminal_nodes.push_back(dynamic_pointer_cast<Aterminal>(std::move(curr)));
        --step;
        index = Prev[step][origin][index];
        curr = DFS(step, origin, index, memo, S, input, Up, Prev, Nullable);
    }
    if(!curr) return make_unique<Packed>(std::move(terminal_nodes));
    return make_unique<Packed>(std::move(terminal_nodes), dynamic_pointer_cast<Anon_terminal>(curr));
}
s_pA DFS(const ui& step, const ui& origin, const ui& index, u_mUs_pA& memo, const vvvE& S,
    const vS& input, const vvvvU& Up, const vvvui& Prev, const u_mUui& Nullable){
    using enum node_type;
    if(!step) return nullptr;// Left end of input string
    auto itm = memo.find({step - 1, origin, index});
    if(itm != memo.end()) return itm->second;// Dynamic Programming
    const Earley_tuple& Et = S[step - 1][origin][index];
    if(!Et.pos) return nullptr;// Left end of preoduction rule
    if(Et.Rule->RHS[Et.pos - 1]->type() == t){// symbol just before dot is terminal
        rule_terminal* s = d_cRT_(Et.Rule->RHS[Et.pos - 1].get());// Is it allowed to cast away constness?
        s_pA curr = make_shared<Aterminal>(step - 1, s->it, input[step - 1].space);
        memo[{step - 1, origin, index}] = curr;
        return curr;
    }

    rule_non_terminal* s = d_cRN_(Et.Rule->RHS[Et.pos - 1].get());
    vu_pI possibilities;
    for(auto& up:Up[step - 1][origin][index]){
        u_pP child = create_Packed(step, up.prev_i, up.up_k, memo, S, input, Up, Prev, Nullable);
        u_pP prev = create_Packed(up.prev_i, origin, up.prev_k, memo, S, input, Up, Prev, Nullable);
        auto itr = S[step - 1][up.prev_i][up.up_k].Rule;
        possibilities.emplace_back(itr, std::move(child), std::move(prev));
    }
    auto itn = Nullable.find({step - 1, origin, index});
    if(itn != Nullable.end()){
        u_pP prev = create_Packed(step, origin, itn->second, memo, S, input, Up, Prev, Nullable);
        auto itr = S[step - 1][origin][index].Rule->RHS[S[step - 1][origin][index].pos];
        possibilities.emplace_back(itr, nullptr, prev);
    }
    s_pA curr = make_shared<Anon_terminal>(step - 1, Et.Rule->symbol_it);

}
Anode* parser(const vS& input, const string& start_symbol){
    ui N = input.size();
    vvvvU Up;
    vvvui Prev;
    u_mUui Nullable;
    vvvE S = Earley_algorithm(N, input, start_symbol, Up, Prev, Nullable);
    if(S[N][0].empty()){
        cerr << "failed to parse";
        for(auto& s:input) cerr << " " << s;
        abort();
    }
    if(S[N][0].size() > 1){
        cerr << "Earley Algorithm error multiple start production rules";
        abort();
    }
    for(ui i=0; i<=N; ++i){// Just resizing to ensure no segmentation fault because invalid position access
        for(ui j=0; j<=i; ++j){// It is guaranteed that it will never decrease size
            Up[i][j].resize(S[i][j].size());
            Prev[i][j].resize(S[i][j].size());
            // Nullable[i][j].resize(S[i][j].size());
        }
    }
    u_mUs_pA memo;// Also plays the role of visited set
    s_pA root = DFS(N, 0, 0, memo, S, input, Up, Nullable);
}

/* PPF to AST conversion
void PPF_to_tokens_helper(Anode* input, vS& answer){
    using enum node_type;
    if(input->type() == t) answer.emplace_back(new symbol(input->name(), d_cAt_(input)->space));
    else{
        if(d_cAn_(input)->possibilities.empty()){
            cerr << "no node can have empty possibilities";
            abort();
        }
        for(auto& n1:d_cAn_(input)->possibilities[0].first) PPF_to_tokens_helper(n1.get(), answer);
    }
}
vS PPF_to_tokens(Anode* input){
    vS answer;
    PPF_to_tokens_helper(input, answer);
    return answer;   
}
void PPF_verifier(Anode* input){
    using enum node_type;
    using enum tokens;
    if(!input){
        cerr << "nullptr input";
        abort();
    }
    
    switch(input->sub_type()){
        case R: break;
        case ST: case LT: case SF: case LF:{
            if(input->type() == t){
                cerr << "terminal node type when subtype is " << print(input->sub_type());
                abort();
            }
            break;
        }
        default:{
            if(input->type() == n){
                cerr << "non-terminal node type when subtype is " << print(input->sub_type());
                abort();
            }
        }
    }

    if(input->type() == n){
        Anon_terminal* n1 = d_cAn_(input);
        if(n1->possibilities.empty()){
            cerr << "non-terminal node must have atleast 1 possibile definition";
            abort();
        }
        for(auto& possibility:n1->possibilities){
            for(auto& n2:possibility.first){
                if(!n2){
                    cerr << "every element of definition must not be nullptr";
                    abort();
                }
            }
        }

        if(input->sub_type() == R){
            if(n1->possibilities.size() != 2){
                cerr << "non-terminal repitition placeholder must have exactly 2 possibilities";
                abort();
            }
            if(!n1->possibilities[0].first.empty() && !n1->possibilities[1].first.empty()){
                cerr << "Atleast one possibility of non-terminal repitition placeholder"
                << " must be an empty string" << endl;
                abort();
            }
            if(n1->possibilities[0].first.empty() && n1->possibilities[1].first.empty()){
                cerr << "Atleast one possibility of non-terminal repitition placeholder"
                << " must not be an empty string" << endl;
                abort();
            }
            auto n2 = n1->possibilities[0].first.empty() ? n1->possibilities[1].first : n1->possibilities[0].first;
            if(n2.back()->type() != n || n2.back()->sub_type() != R || n2.back()->name() != n1->name()){
                cerr << "Last element of definition must be the same repitition placeholder";
                abort();
            }
        }else for(auto& possibility:n1->possibilities){
            if(possibility.first.empty()){
                cerr << "no possibility can have empty definition";
                abort();
            }
        }
    }
}

node::node(const u_msTc_i& it = symbol_table.end()): it(it){}
string node::name() const{ return it->first;}
tokens node::sub_type() const{ return it->second;}
terminal::terminal(const ui& space = 0, const u_msTc_i& it = symbol_table.end()):
    node(it), space(space){}
non_terminal::non_terminal(const u_msTc_i& it = symbol_table.end(), vu_pN&& definition = {}):
    node(it), definition(std::move(definition)){}

vs tokens_to_rules(const vu_pA& input){
    vs answer;
    for(auto& n1:input) answer.emplace_back(n1->name());
    return answer;
}
node* ambiguity_resolver(Anode* input){
    if(!input) return nullptr;
    using enum tokens;
    using enum node_type;
    if(input->type() == t) return new terminal(d_cAt_(input)->space, input->it);

    Anon_terminal* n1 = d_cAn_(input);
    if(n1->sub_type() == R){
        // auto itn = Production_Rules.find(n1->name());
        // if(itn == Production_Rules.end() || itn->second.empty()){
        //     cerr << "No production rule found for repitition placeholder " << n1->name();
        //     abort();
        // }
        const auto& definition = n1->possibilities.size()==1 ? n1->possibilities[0] :
        n1->possibilities[0].second < n1->possibilities[1].second ? n1->possibilities[1] : n1->possibilities[0];
        // auto itn2 = itn->second.find(tokens_to_rules(definition));
        // if(itn2 == itn->second.end()){
        //     cerr << "Production rule ";
        //     for(auto& str:tokens_to_rules(n1->possibilities[0])) cout << str << " ";
        //     cout << endl << "does not exist for non-terminal repitition placeholder " << n1->name();
        // }
        // if(itn2->second < 0) return new non_terminal(n1->it, {});
        vu_pN new_definition;
        // for(auto& n2:n1->possibilities[0]) new_definition.emplace_back(ambiguity_resolver(n2.get()));
        for(auto& n2:definition.first) new_definition.emplace_back(ambiguity_resolver(n2.get()));
        return new non_terminal(n1->it, std::move(new_definition));
    }

    // auto itn = n1->sub_type()==ST || n1->sub_type()==LT ? Production_Rules.find("_T") : Production_Rules.find("_F");
    v_vpvu_pAfc_i it_max;
    // float max_priority = itn->second.find(tokens_to_rules(*n1->possibilities.begin()))->second;
    float max_priority = n1->possibilities[0].second;
    for(auto it=n1->possibilities.begin(); it!=n1->possibilities.end(); ++it){
        // float curr_priority = itn->second.find(tokens_to_rules(*it))->second;
        float curr_priority = it->second;
        if(curr_priority == max_priority) it_max.push_back(it);
        if(curr_priority > max_priority){
            max_priority = curr_priority;
            it_max = {it};
        }
    }

    v_vpvu_pAfc_i it_max2 = {};
    vui RHS_priority;
    for(auto& n2:it_max[0]->first) RHS_priority.push_back(n2->size());
    for(auto& it:it_max){
        vui temp_priority;
        for(auto& n2:it->first) temp_priority.push_back(n2->size());
        if(temp_priority == RHS_priority) it_max2.push_back(it);
        if(temp_priority > RHS_priority){
            it_max2 = {it};
            RHS_priority = temp_priority;
        }
    }
    
    ui query = 0;
    for(ui i=1; i<it_max2.size(); ++i){
        auto it1 = it_max2[query]->first.begin();
        auto it2 = it_max2[i]->first.begin();
        while(it1 != it_max2[query]->first.end()){
        if(it2 == it_max2[i]->first.end()) break;
            if(**it1 < **it2){
                query = i;
                break;
            }
            if(**it2 < **it1) break;
            ++it1;
            ++it2;
        }
    }
    vu_pN new_definition;
    for(auto& n2:it_max2[query]->first) new_definition.emplace_back(ambiguity_resolver(n2.get()));
    return new non_terminal(n1->it, std::move(new_definition));
}
void AST_verifier(node* input){
    using enum node_type;
    using enum tokens;
    if(!input){
        cerr << "nullptr input";
        abort();
    }
    
    switch(input->sub_type()){
        case R: break;
        case ST: case LT: case SF: case LF:{
            if(input->type() == t){
                cerr << "terminal node type has subtype " << print(input->sub_type());
                abort();
            }
            break;
        }
        default:{
            if(input->type() == n){
                cerr << "non-terminal node type has subtype " << print(input->sub_type());
                abort();
            }
        }
    }

    if(input->type() == n){
        non_terminal* n1 = d_cn_(input);
        for(auto& n2:n1->definition){
            if(!n2){
                cerr << "every element of definition must not be nullptr";
                abort();
            }
        }

        if(n1->sub_type() == R){
            if(!n1->definition.empty()){
                auto n2 = n1->definition.back().get();
                if(n2->type() != n || n2->sub_type() != R || n2->name() != n1->name()){
                    cerr << "Last element of definition must be the same repitition placeholder";
                    abort();
                }
            }
        }else if(n1->definition.empty()){
            cerr << "non-terminal node can't have empty definition";
            abort();
        }
    }
}
*/