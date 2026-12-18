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
List* List::copy() const{
    if(!next) return new List(val->copy());
    return new List(val->copy(), next->copy());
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
void non_terminal::get_free_helper(u_sS_ID& free, u_sS_ID& scoped, const bool& in_quantifier) const{
    using enum tokens;
    if(in_quantifier){
        // if(type() != V){
        //     cerr << "unexpected node";
        //     abort();
        // }
        definition->val->get_free_helper(free, scoped, true);
        return;
    }
    if(!definition) return;
    ss_t scoped_pos = scoped_var();
    if(!scoped_pos.empty()){
        size_t curr_pos = *scoped_pos.begin();
        const List* curr = definition->next_(curr_pos);
        curr->val->get_free_helper(free, scoped, true);
        auto it2 = scoped_pos.begin();
        auto it1 = it2++;
        while(it2 != scoped_pos.end()){
            curr_pos = *it2 - *it2;
            curr = curr->next_(curr_pos);
            curr->val->get_free_helper(free, scoped, true);
            ++it1;
            ++it2;
        }
    }
}
void non_terminal::get_bounded_helper(u_sS_ID& bounded, const bool& in_quantifier) const{

}
void non_terminal::bounded_free_helper(u_sS_ID& free, u_sS_ID& bounded, u_sS_ID& scoped, const bool& in_quantifier) const{

}
bool non_terminal::is_free_helper(const Symbol_ID& input, u_sS_ID& scoped, const bool& in_quantifier) const{

}
bool non_terminal::is_bounded_helper(const Symbol_ID& input, const bool& in_quantifier) const{

}
