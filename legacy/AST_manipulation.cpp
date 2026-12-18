#include "AST_manipulation.h"

// ostream& operator<<(ostream& os, const node& obj){
//     os << obj.name() << " ";
//     return os;
// }
// string non_terminal::signature() const{
//     using enum node_type;
//     string answer;
//     non_terminal::linked_list* curr = definition.get();
//     while(curr){
//         answer += *curr->val;
//         curr = curr->next.get();
//     }
//     return answer;
// }
// vu_pR non_terminal::generate_rule() const{
//     using enum node_type;
//     vu_pR answer;
//     non_terminal::linked_list* curr = definition.get();
//     while(curr){
//         if(curr->val->type() == t) answer.emplace_back(make_unique<rule_terminal>(curr->val->iterator()));
//         else answer.emplace_back(make_unique<rule_non_terminal>(string(*curr->val)));
//         curr = curr->next.get();
//     }
//     return answer;
// }

bool terminal::same_as(const node* other) const{
    if(!other->is_terminal()) return false;
    return id == d_c_t_(other)->id;
}
void terminal::verify() const{
    if(id == INVALID){
        cerr << "invalid symbol id " << space;
        abort();
    }
    if(id >= symbol_table.size()){
        cerr << "symbol id OOB(" << id << ") " << space;
        abort();
    }
    symbol().verify();
}

size_t List::size() const{ return val->size() + (next ? next->size() : 0);}
List* List::end(){
    if(next) return next->end();
    return this;
}
bool List::operator==(const List& other) const{
    if(next && other.next && *next != *other.next) return false;
    if(next || other.next) return false;
    return val->same_as(other.val.get());
}
List::operator string() const{ return string(*val) + (next ? string(*next) : "");}
void List::verify() const{
    if(!val){
        cerr << "nullptr val of List";
        abort();
    }
    val->verify();
    if(next) next->verify();
}
u_pL List::copy() const{
    if(!next) return make_unique<List>(val->copy());
    return make_unique<List>(val->copy(), next->copy());
}
const List* List::find_List(size_t& pos) const{
    if(!pos) return this;
    const List* answer = val->find_List(pos);
    if(!answer && !next) return nullptr;
    return next->find_List(pos);
}
size_t List::length() const{
    if(!next) return 1;
    return 1 + next->length();
}
const List* List::next_(size_t& pos) const{
    auto answer = this;
    while(answer && pos--) answer = answer->next.get();
    return answer;
}
Symbol& List::child_symbol() const{
    if(is_terminal()) return d_ct_(val.get())->symbol();
    return d_cn_(val.get())->LHS_symbol();
}
bool List::placeholder_map(u_mS_ID_n_& answer, vS_ID::const_iterator it, vS_ID::const_iterator end) const{
    using enum tokens;
    if(it == end){
        cerr << "malformed node";
        abort();
    }
    if(belongs_to(symbol_table[*it].type, set({R, rV, dV, rT, dT, rU, dU, rF, dF}))){
        answer[*it] = val.get();
        ++it;
        if(next) return next->placeholder_map(answer, it, end);
        return false;
    }
    if(val->is_terminal()){
        if(d_ct_(val.get())->id == *it){
            ++it;
            if(next) return next->placeholder_map(answer, it, end);
            return false;
        }
        return true;
    }
    if(!d_cn_(val.get())->definition){
        cerr << "malformed node";
        abort();
    }
    if(d_cn_(val.get())->definition->placeholder_map(answer, it, end)) return true;
    if(next) return next->placeholder_map(answer, it, end);
    return false;
}
void List::expand() const{
    if(!val->is_terminal()){
        cerr << "non-terminal node can't be expanded";
        abort();
    }
    switch(d_ct_(val.get())->purpose()){

    }
}

bool non_terminal::same_as(const node* other) const{
    if(other->is_terminal()) return false;
    auto other2 = d_c_n_(other);
    if(definition && other2->definition && *definition != *other2->definition) return false;
    if(definition || other2->definition) return false;
    return id == other2->id;
}
void non_terminal::verify() const{
    if(id == INVALID){
        cerr << "invalid rule id ";
        abort();
    }
    if(id >= rule_table.size()){
        cerr << "rule id OOB(" << id << ") ";
        abort();
    }
    rule().verify();
    if(definition) definition->verify();
    if(length() != RHS().size()){
        cerr << "rule length mismatch";
        abort();
    }
    List* curr1 = definition.get();
    auto curr2 = RHS().begin();
    while(curr1){
        if(curr1->type() != creating_token(symbol_table[*curr2].type)){
            cerr << "rule signature mismatch";
            abort();
        }
        curr1 = curr1->next.get();
        ++curr2;
    }
}
const Symbol_ID& non_terminal::first_child_symbol() const{
    List* curr = definition.get();
    while(curr){
        const Symbol_ID& answer = definition->val->first_child_symbol();
        if(answer != INVALID) return answer;
        curr = curr->next.get();
    }
    return INVALID;
}
void non_terminal::get_free_helper(u_sS_ID& free, u_sS_ID& scoped) const{
    using enum tokens;
    if(!definition) return;
    const ss_t& scoped_pos = scoped_var();
    ss_t to_remove;
    if(!scoped_pos.empty()){
        size_t curr_pos = *scoped_pos.begin();
        const List* curr = definition->next_(curr_pos);
        // if(curr->val->type() != V){
        //     cerr << "unexpected node";
        //     abort();
        // }
        Symbol_ID s1 = curr->val->first_child_symbol();
        // if(s1 == INVALID){
        //     cerr << "unexpected node";
        //     abort();
        // }
        if(scoped.insert(s1).second) to_remove.insert(s1);
        auto it2 = scoped_pos.begin();
        auto it1 = it2++;
        while(it2 != scoped_pos.end()){
            curr_pos = *it2 - *it2;
            curr = curr->next_(curr_pos);
            // if(curr->val->type() != V){
            //     cerr << "unexpected node";
            //     abort();
            // }
            s1 = curr->val->first_child_symbol();
            // if(s1 == INVALID){
            //     cerr << "unexpected node";
            //     abort();
            // }
            if(scoped.insert(s1).second) to_remove.insert(s1);
            ++it1;
            ++it2;
        }
    }
    List* curr = definition.get();
    while(curr){
        curr->val->get_free_helper(free, scoped);
        curr = curr->next.get();
    }
    for(auto& s2:to_remove) scoped.erase(s2);
}
void non_terminal::get_bounded_helper(u_sS_ID& bounded) const{
    using enum tokens;
    if(!definition) return;
    const ss_t& scoped_pos = scoped_var();
    if(!scoped_pos.empty()){
        size_t curr_pos = *scoped_pos.begin();
        const List* curr = definition->next_(curr_pos);
        // if(curr->val->type() != V){
        //     cerr << "unexpected node";
        //     abort();
        // }
        Symbol_ID s1 = curr->val->first_child_symbol();
        // if(s1 == INVALID){
        //     cerr << "unexpected node";
        //     abort();
        // }
        bounded.insert(s1);
        auto it2 = scoped_pos.begin();
        auto it1 = it2++;
        while(it2 != scoped_pos.end()){
            curr_pos = *it2 - *it2;
            curr = curr->next_(curr_pos);
            // if(curr->val->type() != V){
            //     cerr << "unexpected node";
            //     abort();
            // }
            s1 = curr->val->first_child_symbol();
            // if(s1 == INVALID){
            //     cerr << "unexpected node";
            //     abort();
            // }
            bounded.insert(s1);
            ++it1;
            ++it2;
        }
    }
    List* curr = definition.get();
    while(curr){
        curr->val->get_bounded_helper(bounded);
        curr = curr->next.get();
    }
}
void non_terminal::bounded_free_helper(u_sS_ID& free, u_sS_ID& bounded, u_sS_ID& scoped) const{
    using enum tokens;
    if(!definition) return;
    const ss_t& scoped_pos = scoped_var();
    ss_t to_remove;
    if(!scoped_pos.empty()){
        size_t curr_pos = *scoped_pos.begin();
        const List* curr = definition->next_(curr_pos);
        // if(curr->val->type() != V){
        //     cerr << "unexpected node";
        //     abort();
        // }
        Symbol_ID s1 = curr->val->first_child_symbol();
        // if(s1 == INVALID){
        //     cerr << "unexpected node";
        //     abort();
        // }
        if(scoped.insert(s1).second){
            to_remove.insert(s1);
            bounded.insert(s1);
        }
        auto it2 = scoped_pos.begin();
        auto it1 = it2++;
        while(it2 != scoped_pos.end()){
            curr_pos = *it2 - *it2;
            curr = curr->next_(curr_pos);
            // if(curr->val->type() != V){
            //     cerr << "unexpected node";
            //     abort();
            // }
            s1 = curr->val->first_child_symbol();
            // if(s1 == INVALID){
            //     cerr << "unexpected node";
            //     abort();
            // }
            if(scoped.insert(s1).second) to_remove.insert(s1);
            ++it1;
            ++it2;
        }
    }
    List* curr = definition.get();
    while(curr){
        curr->val->bounded_free_helper(free, bounded, scoped);
        curr = curr->next.get();
    }
    for(auto& s2:to_remove) scoped.erase(s2);
}
bool non_terminal::is_free(const Symbol_ID& input) const{
    using enum tokens;
    if(!definition) return false;
    const ss_t& scoped_pos = scoped_var();
    if(!scoped_pos.empty()){
        size_t curr_pos = *scoped_pos.begin();
        const List* curr = definition->next_(curr_pos);
        // if(curr->val->type() != V){
        //     cerr << "unexpected node";
        //     abort();
        // }
        if(input == curr->val->first_child_symbol()) return false;
        auto it2 = scoped_pos.begin();
        auto it1 = it2++;
        while(it2 != scoped_pos.end()){
            curr_pos = *it2 - *it2;
            curr = curr->next_(curr_pos);
            // if(curr->val->type() != V){
            //     cerr << "unexpected node";
            //     abort();
            // }
            if(input == curr->val->first_child_symbol()) return false;
            ++it1;
            ++it2;
        }
    }
    List* curr = definition.get();
    while(curr){
        if(curr->val->is_free(input)) return true;
        curr = curr->next.get();
    }
    return false;
}
bool non_terminal::is_bounded(const Symbol_ID& input) const{
    using enum tokens;
    if(!definition) return false;
    const ss_t& scoped_pos = scoped_var();
    if(!scoped_pos.empty()){
        size_t curr_pos = *scoped_pos.begin();
        const List* curr = definition->next_(curr_pos);
        // if(curr->val->type() != V){
        //     cerr << "unexpected node";
        //     abort();
        // }
        if(input == curr->val->first_child_symbol()) return true;
        auto it2 = scoped_pos.begin();
        auto it1 = it2++;
        while(it2 != scoped_pos.end()){
            curr_pos = *it2 - *it2;
            curr = curr->next_(curr_pos);
            // if(curr->val->type() != V){
            //     cerr << "unexpected node";
            //     abort();
            // }
            if(input == curr->val->first_child_symbol()) return true;
            ++it1;
            ++it2;
        }
    }
    List* curr = definition.get();
    while(curr){
        if(curr->val->is_free(input)) return true;
        curr = curr->next.get();
    }
    return false;
}
const node* non_terminal::find(const Symbol_ID& input, size_t& pos) const{
    List* curr = definition.get();
    while(curr){
        const node* answer = curr->val->find(input, pos);
        if(answer) return answer;
        curr = curr->next.get();
    }
    return nullptr;
}
const non_terminal* non_terminal::parent(const node* const input) const{
    List* curr = definition.get();
    while(curr){
        if(curr->val.get() == input) return this;
        const non_terminal* answer = curr->val->parent(input);
        if(answer) return answer;
        curr = curr->next.get();
    }
    return nullptr;
}
p_n__N_ non_terminal::parent(const Symbol_ID& input, size_t& pos) const{
    List* curr = definition.get();
    while(curr){
        if(curr->val->is_terminal() && d_ct_(curr->val.get())->id == input){
            if(pos) --pos;
            else return {this, curr->val.get()};
        }
        p_n__N_ answer = curr->val->parent(input, pos);
        if(answer.first) return answer;
        curr = curr->next.get();
    }
    return {nullptr, nullptr};
}
u_mS_ID_n_ non_terminal::placeholder_map() const{
    if(!definition && owner_symbol()==INVALID) return {};
    if(!definition || owner_symbol()==INVALID){
        cerr << "malformed node";
        abort();
    }
    u_mS_ID_n_ answer;
    auto it = symbol_table[owner_symbol()].definition.begin();
    if(definition->placeholder_map(answer, it, symbol_table[owner_symbol()].definition.end())){
        cerr << "definition does not match";
        abort();
    }
    if(it != symbol_table[owner_symbol()].definition.end()){
        cerr << "malformed node";
        abort();
    }
    return answer;
}

