#include "parser.h"

/*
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
*/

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

// string node::name() const{ return it->first;}
ostream& operator<<(ostream& os, const node& obj){
    os << obj.name() << " ";
    return os;
}
terminal::terminal(const msTc_i& its = symbol_table.end(), const ui& space = 0): its(its), space(space){}
non_terminal::non_terminal(const sR_Tc_i& itr = Production_Rules.begin()->second.end(), u_pL&& definition = {}):
    itr(itr), definition(std::move(definition)){}
string non_terminal::signature() const{
    using enum node_type;
    string answer;
    non_terminal::linked_list* curr = definition.get();
    while(curr){
        answer += *curr->val;
        curr = curr->next.get();
    }
    return answer;
}
vu_pR non_terminal::generate_rule() const{
    using enum node_type;
    vu_pR answer;
    non_terminal::linked_list* curr = definition.get();
    while(curr){
        if(curr->val->type() == t) answer.emplace_back(make_unique<rule_terminal>(curr->val->iterator()));
        else answer.emplace_back(make_unique<rule_non_terminal>(string(*curr->val)));
        curr = curr->next.get();
    }
    return answer;
}
ui non_terminal::linked_list::size() const{ return val->size() + (next ? next->size() : 0);}
non_terminal::linked_list* non_terminal::linked_list::end(){
    if(next) return next->end();
    return this;
}

bool search_earley(const vE& S_i_j, const Earley_tuple& Et){// returns true if found
    for(auto& Et1:S_i_j) if(Et1 == Et) return true;
    return false;
}
bool search_earley(const vE& S_i_j, const string& LHS, const sR_Tc_i& Rule, const ui& pos = 0){
    for(auto& Et:S_i_j) if(Et.LHS == LHS && Et.Rule == Rule && Et.pos == pos) return true;
    return false;
}
void resolve_ambiguity(u_mUU& Up, const ui& step, const ui& origin, const ui& index,// CHECK ONCE
    const ui& prev_i, const ui& prev_k, const ui& up_k, const vvvE& S, const ui& N){// (ig we are doing opposite order)
    auto it = Up.find({step, origin, index});
    if(it == Up.end()) Up[{step, origin, index}] = {prev_i, prev_k, up_k};
    else{
        ui old_priority = (it->second.prev_i == N+1) ?// Handling repitition placeholders which have null productions
            Nullable[d_cRT_(S[step][origin][it->second.prev_k].next())->it] :
            S[step][it->second.prev_i][it->second.up_k].Rule->priority;
        ui new_priority = (prev_i == N+1) ?
            Nullable[d_cRT_(S[step][origin][it->second.prev_k].next())->it] :
            S[step][prev_i][up_k].Rule->priority;
            
        if(old_priority < new_priority) return;
        if(old_priority > new_priority) Up[{step, origin, index}] = {prev_i, prev_k, up_k};
        else{
            if(it->second.prev_i < prev_i) Up[{step, origin, index}] = {prev_i, prev_k, up_k};
            // We prefer rightmost derivation i.e. 2 + 3 + 4 = (2 + 3) + 4
        }
    }
}
void Predict(const string& LHS, vE& S_i_i, qpuiui& curr, const ui& i){
    for(auto it=Production_Rules[LHS].begin(); it!=Production_Rules[LHS].end(); ++it){
        if(!search_earley(S_i_i, LHS, it)){
            S_i_i.emplace_back(LHS, it);
            curr.emplace(i, S_i_i.size() - 1);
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
ui Aycock(const Earley_tuple& Et, vvvE& S, qpuiui& curr, const ui& i, const ui& j, const ui& k, const ui& N, u_mUU& Up){
    S[i][j].emplace_back(Et.LHS, Et.Rule, Et.pos + 1);
    const auto& k_new = S[i][j].size() - 1;
    curr.emplace(j, k_new);
    // return k_new;
    resolve_ambiguity(Up, i, j, k_new, N + 1, k, 0, S, N);
    // if(Nullable_i_j.size() <= k_new) Nullable_i_j.resize(k_new + 1);
    // Nullable_i_j[k_new] = k;
}
vpuiE Completion_helper(const string& LHS, const vvvE& S, u_mUU& Up, const ui& i, const ui& j, const ui& k, const ui& N){
    vpuiE answer;
    //for(const auto& Et:S[j]) if(Et.RHS->first[Et.pos]->name() == LHS){
    // for(ui l=0; l<S_j.size(); ++l) for(const auto& Et:S_j[l]) if(Et.next() && Et.next()->name() == LHS){
    for(ui l=0; l<S[j].size(); ++l){
        auto k_new = S[i][l].size();
        for(ui m=0; m<S[j][l].size(); ++m){
            if(S[j][l][m].next() && S[j][l][m].next()->name() == LHS && !search_earley(S[i][l], S[j][l][m])){
                answer.emplace_back(l, S[j][l][m]);
                ++answer.back().second.pos;
                // if(Up_i[l].size() <= k_new) Up_i[l].resize(k_new + 1);
                // Up_i[l][k_new].emplace_back(j, m, k);
                resolve_ambiguity(Up, i, l, k_new, j, m, k, S, N);
                ++k_new;
            }
        }
    }
    return answer;
}
void Complete(const Earley_tuple& Et, vvvE& S, qpuiui& curr, u_mUU& Up, const ui& i, const ui& j, const ui& k, const ui& N){
    vpuiE to_add = Completion_helper(Et.LHS, S, Up, i, j, k, N);
    for(auto& pEt:to_add){
        curr.emplace(pEt.first, S[i][pEt.first].size());
        S[i][pEt.first].emplace_back(std::move(pEt.second));
    }
}
vvvE Earley_algorithm(const ui& N, const vS& input, const string& start_symbol, u_mUU& Up, vvvui& Prev){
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
    // Up.resize(N + 1);
    Prev.resize(N + 1);
    // Nullable.resize(N + 1);
    for(ui i=0; i<=N; ++i){
        S[i].resize(i + 1);
        Prev[i].resize(i + 1);
        // Up[i].resize(i + 1);
        // Nullable[i].resize(i + 1);
    }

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
            if(!rs) Complete(S[i][j][k], S, curr, Up, i, j, k, N);// End of string
            else switch(rs->type()){
                case n:{// Non-nullable non-terminal
                    Predict(S[i][j][k].LHS, S[i][i], curr, i);
                    break;
                }
                default:{
                    if(d_cRT_(rs)->sub_type() == R){// Nullable non-terminal(repitition placeholder)
                    Aycock(S[i][j][k], S, curr, i, j, k, N, Up);
                    // Nullable[{i, j, Aycock(S[i][j][k], S[i][j], curr, j, k)}] = k;
                    Predict(S[i][j][k].LHS, S[i][j], curr, i); 
                    }else if(input[i].name() == rs->name()) Scan(S[i][j][k], S[i+1][j], next, j, Prev[i+1][j], k);// Terminal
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
u_pL create_list(ui step, const ui& origin, ui index, const ui& N,
    const vvvE& S, const vS& input, const u_mUU& Up, const vvvui& Prev){
    using enum node_type;
    node* curr = create_node(step, origin, index, N, S, input, Up, Prev);
    if(!curr) return nullptr;
    Up_helper next_up;
    if(curr->type() == t) next_up = {step - 1, origin, Prev[step][origin][index]};
    else{
        auto temp = Up.at({step - 1, origin, index});
        next_up = {temp.prev_i + 1, origin, temp.prev_k};
        if(next_up.prev_i == N + 2) next_up.prev_i = step;
    }
    u_pL next = create_list(next_up.prev_i, next_up.prev_k, next_up.up_k, N, S, input, Up, Prev);
    return make_unique<non_terminal::linked_list>(make_unique<node>(curr), std::move(next));

    // while(curr && curr->type() == t){
    //     terminal_nodes.push_back(dynamic_pointer_cast<Aterminal>(std::move(curr)));
    //     --step;
    //     index = Prev[step][origin][index];
    //     curr = create_node(step, origin, index, visited, S, input, Up, Prev, Nullable);
    // }
    // if(!curr) return make_unique<Packed>(std::move(terminal_nodes));
    // return make_unique<Packed>(std::move(terminal_nodes), dynamic_pointer_cast<Anon_terminal>(curr));
}
node* create_node(const ui& step, const ui& origin, const ui& index, const ui& N,
    const vvvE& S, const vS& input, const u_mUU& Up, const vvvui& Prev){
    using enum node_type;
    using enum tokens;
    if(!step) return nullptr;// Left end of input string
    
    const Earley_tuple& Et = S[step - 1][origin][index];
    if(!Et.pos) return nullptr;// Left end of preoduction rule
    if(Et.Rule->RHS[Et.pos - 1]->type() == t && d_cRT_(Et.Rule->RHS[Et.pos - 1].get())->sub_type() != R){
        rule_terminal* s = d_cRT_(Et.Rule->RHS[Et.pos - 1].get());// symbol just before dot is terminal
        return new terminal(s->it, input[step - 1].space);// Is it allowed to cast away constness?
    }

    // rule_non_terminal* s = d_cRN_(Et.Rule->RHS[Et.pos - 1].get());
    auto temp = Up.at({step - 1, origin, index});// It is guaranteed to succeed
    u_pL l1 = create_list(step, temp.prev_i, temp.up_k, N, S, input, Up, Prev);
    l1 = std::move(reverse_list(std::move(l1)));
    return new non_terminal(Et.Rule, std::move(l1));
    // vu_pI possibilities;
    // for(auto& up:Up[step - 1][origin][index]){
    //     u_pP child = create_list(step, up.prev_i, up.up_k, visited, S, input, Up, Prev, Nullable);
    //     u_pP prev = create_list(up.prev_i, origin, up.prev_k, visited, S, input, Up, Prev, Nullable);
    //     auto itr = S[step - 1][up.prev_i][up.up_k].Rule;
    //     possibilities.emplace_back(itr, std::move(child), std::move(prev));
    // }
    // auto itn = Nullable.find({step - 1, origin, index});
    // if(itn != Nullable.end()){
    //     u_pP prev = create_list(step, origin, itn->second, visited, S, input, Up, Prev, Nullable);
    //     auto itr = S[step - 1][origin][index].Rule->RHS[S[step - 1][origin][index].pos];
    //     possibilities.emplace_back(itr, nullptr, prev);
    // }
    // s_pA curr = make_shared<Anon_terminal>(step - 1, Et.Rule->symbol_it);

}
node* parser(const vS& input, const string& start_symbol){
    ui N = input.size();
    u_mUU Up;
    vvvui Prev;
    vvvE S = Earley_algorithm(N, input, start_symbol, Up, Prev);
    if(S[N][0].empty()){
        cerr << "failed to parse";
        for(auto& s:input) cerr << " " << s;
        abort();
    }
    if(S[N][0].size() > 1){
        cerr << "Earley Algorithm error multiple start production rules";
        abort();
    }
    for(ui i=0; i<=N; ++i){// Just resizing to ensure no segmentation fault because of invalid position access
        for(ui j=0; j<=i; ++j){// It is guaranteed that it will never decrease size
            // Up[i][j].resize(S[i][j].size());
            Prev[i][j].resize(S[i][j].size());
            // Nullable[i][j].resize(S[i][j].size());
        }
    }
    node* root = create_node(N, 0, 0, N, S, input, Up, Prev);
}

void verify_list(const u_pL& input){
    if(!input) return;
    if(!input->val){
        cerr << "linked list points to nullptr node";
        abort();
    }
    verify_list(input->next);
    verify_node(input->val.get());
}
void verify_node(node* input){
    using enum node_type;
    using enum tokens;
    if(!input) return;
    
    // switch(input->sub_type()){
    //     // case R: break;
    //     case R: case ST: case LT: case SF: case LF:{
    //         if(input->type() == t){
    //             cerr << "terminal node type has subtype " << print(input->sub_type());
    //             abort();
    //         }
    //         break;
    //     }
    //     default:{
    //         if(input->type() == n){
    //             cerr << "non-terminal node type has subtype " << print(input->sub_type());
    //             abort();
    //         }
    //     }
    // }
    if(input->sub_type() == id && input->type() == n){
        cerr << "non-terminal node has subtype identifier";
        abort();
    }
    if(input->type() == t && input->sub_type() != id){
        cerr << "terminal node has subtype " << print_enum(input->type());
        abort();
    }

    if(input->type() == n){
        non_terminal* n1 = d_cn_(input);
        if(!n1->definition && n1->sub_type() != R){
            cerr << "definition of non-terminal which is not repitition placeholder cant be empty";
            abort();
        }
        verify_list(n1->definition);
        switch(n1->sub_type()){
            case R:{
                if(!n1->definition) break;
                node* n2 = n1->definition->end()->val.get();
                if(n2->type() != n){
                    cerr << "end of definition of repitition placeholder must be a non-terminal node";
                    abort();
                }
                if(d_cn_(n2)->itr != n1->itr){
                    cerr << "end of definition of repitition placeholder is not same repitition placeholder";
                    abort();
                }
            }
            case ST: case SF: case PF: case LT: case LF: break;
            default:{
                if(n1->definition->next){
                    cerr << "non_terminal node subtype " << print_enum(n1->sub_type()) << " has long definition";
                    abort();
                }
            }
        }
        switch(n1->sub_type()){
            case ST: case SF: case PF: case R: case LT: case LF: break;
            default:{
                node* n2 = n1->definition->val.get();
                switch(n2->sub_type()){
                    case id: break;
                    case rV: case dV: if(n1->sub_type() == V) break;
                    default:{
                        cerr << "non-terminal node of sub_type " << print_enum(n1->sub_type());
                        cerr << " stores a non-terminal node of sub_type " << print_enum(n2->sub_type());
                        abort();
                    }
                }
            }
        }
    }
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
*/