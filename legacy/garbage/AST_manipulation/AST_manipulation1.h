#include "lexer.h"

class node{// AST
  public:
    // inline virtual msTc_i iterator() const = 0;
    // inline virtual string name() const{ return iterator()->first;};
    inline virtual bool is_terminal() const{ return false;}
    // inline virtual tokens sub_type() const{ return iterator()->second;};
    inline virtual size_t size() const{ return 1;};
    inline virtual bool same_as(const node* other) const = 0;
    inline friend bool operator==(const node& n1, const node& n2){ return n1.same_as(&n2);}
    inline virtual operator string() const = 0;
    inline friend ostream& operator<<(ostream& os, const node& obj){
        os << string(obj);
        return os;
    }
    inline virtual void verify() const = 0;
    inline virtual node* copy() const = 0;
    inline virtual const List* find_List(size_t& pos) const{
        --pos;
        return nullptr;
    }

    inline virtual void get_free_helper(u_sS_ID& free, u_sS_ID& scoped, const bool& in_quantifier) const = 0;
    inline u_sS_ID get_free() const{
        u_sS_ID free;
        u_sS_ID scoped;
        bool in_quantifier = false;
        get_free_helper(free, scoped, in_quantifier);
        return free;
    }
    inline virtual void get_bounded_helper(u_sS_ID& bounded, const bool& in_quantifier) const = 0;
    inline u_sS_ID get_bounded() const{
        u_sS_ID bounded;
        bool in_quantifier = false;
        get_bounded_helper(bounded, in_quantifier);
        return bounded;
    }
    inline virtual void bounded_free_helper(u_sS_ID& free, u_sS_ID& bounded, u_sS_ID& scoped, const bool& in_quantifier) const = 0;
    inline pu_sS_IDu_sS_ID bounded_free() const{
        u_sS_ID free, bounded;
        u_sS_ID scoped;
        bool in_quantifier = false;
        bounded_free_helper(free, bounded, scoped, in_quantifier);
        return {free, bounded};
    }
    inline virtual bool is_free_helper(const Symbol_ID& input, u_sS_ID& scoped, const bool& in_quantifier) const = 0;
    inline bool is_free(const Symbol_ID& input) const{
        u_sS_ID scoped;
        bool in_quantifier = false;
        return is_free_helper(input, scoped, in_quantifier);
    }
    inline virtual bool is_bounded_helper(const Symbol_ID& input, const bool& in_quantifier) const = 0;
    inline bool is_bounded(const Symbol_ID& input) const{
        bool in_quantifier = false;
        return is_bounded_helper(input, in_quantifier);
    }
    
    virtual ~node() = default;
};
using u_pN = unique_ptr<node>;
class terminal: public node{// Warning: Repitition placeholder can be present in both terminal and non-terminal
  public:
    Symbol_ID id;
    size_t space = 0;
    terminal() = default;
    inline terminal(const Symbol_ID& id, const size_t& space = 0): id(id), space(space){}
    // inline msTc_i iterator() const override{ return its;}
    inline bool is_terminal() const override{ return true;}
    bool same_as(const node* other) const override;

    inline Symbol& symbol() const{ return symbol_table[id];}
    inline string& name() const{ return symbol().name;}
    inline tokens& type() const{ return symbol().type;}
    inline vS_ID& definition() const{ return symbol().definition;}
    inline vR_ID& LHS_rules() const{ return symbol().LHS_rules;}
    inline Rule_ID& generating_rule() const{ return symbol().generating_rule;}

    inline operator string() const override{ return string(space, ' ') + name();}
    void verify() const override;
    inline terminal* copy() const override{ return new terminal(id, space);}

    inline void terminal::get_free_helper(u_sS_ID& free, u_sS_ID& scoped, const bool& in_quantifier) const override{
        using enum tokens;
        if(belongs_to(type(), set({V, rV, dV})) && !scoped.contains(this->id)){
            if(in_quantifier) scoped.insert(this->id);
            else free.insert(this->id);
        }
    }
    inline void terminal::get_bounded_helper(u_sS_ID& bounded, const bool& in_quantifier) const override{
        if(in_quantifier) bounded.insert(id);
    }
    inline void bounded_free_helper(u_sS_ID& free, u_sS_ID& bounded, u_sS_ID& scoped,
        const bool& in_quantifier) const override{
        get_free_helper(free, scoped, in_quantifier);
        get_bounded_helper(bounded, in_quantifier);
    }
    inline bool is_free_helper(const Symbol_ID& input, u_sS_ID& scoped, const bool& in_quantifier) const override{
        if(scoped.contains(input)) return false;
        using enum tokens;
        if(in_quantifier && belongs_to(type(), set({V, rV, dV}))) scoped.insert(this->id);
        return !in_quantifier && input == this->id;
    }
    inline bool is_bounded_helper(const Symbol_ID& input, const bool& in_quantifier) const override{
        return in_quantifier && input == id;
    }

};
class List;
using u_pL = unique_ptr<List>;
class List{
  public:
    u_pN val;// must not be empty
    u_pL next = nullptr;// If empty, denotes end of production rule
    List() = default;
    inline List(node* val, List* next = nullptr): val(val), next(next){}
    size_t size() const;
    List* end();// u_pL may be better return type
    bool operator==(const List& other) const;

    inline bool is_terminal() const{ return val->is_terminal();}
    inline Symbol& child_symbol() const{
        if(is_terminal()) return d_ct_(val.get())->symbol();
        return d_cn_(val.get())->LHS_symbol();
    }
    inline tokens& type() const{ return child_symbol().type;}
    inline string& child_name() const{ return child_symbol().name;}
    size_t length() const;

    operator string() const;
    void verify() const;
    List* copy() const;
    const List* find_List(size_t& pos) const;
    const List* next_(size_t& pos) const;
};
class non_terminal: public node{
  public:
    Rule_ID id;
    u_pL definition = nullptr;// Empty only for null production rule of repitition placeholder
    inline non_terminal(const Rule_ID& id, List* definition = {}): id(id), definition(definition){}
    // inline msTc_i iterator() const override{ return itr->symbol_it;}
    // string signature() const;
    inline size_t size() const override{
        if(definition) return definition->size();
        return 0;
    }
    bool same_as(const node* other) const override;

    inline Production_Rule& rule() const{ return rule_table[id];}
    inline Symbol_ID& LHS() const{ return rule().LHS;}
    inline vS_ID& RHS() const{ return rule().RHS;}
    inline float& priority() const{ return rule().priority;}
    inline Symbol_ID& owner_symbol() const{ return rule().owner_symbol;}
    inline Symbol& LHS_symbol() const{ return symbol_table[LHS()];}
    inline string& LHS_name() const{ return LHS_symbol().name;}
    inline tokens& type() const{ return LHS_symbol().type;}
    inline const ss_t& scoped_var() const{ return rule().scoped_var;}
    inline const Symbol& child_symbol() const{
        if(definition) return definition->child_symbol();
        return static_cast<Symbol_ID>(INVALID);
    }
    // inline vR_ID& LHS_rules() const{ return LHS_symbol().LHS_rules;}
    // inline Rule_ID& generating_rule() const{ return LHS_symbol().generating_rule;}
    // inline List* AST() const{ return LHS_symbol().AST;}

    inline operator string() const override{ return definition ? string(*definition) : "";}
    void verify() const override;
    inline non_terminal* copy() const override{
        if(!definition) return new non_terminal(id);
        return new non_terminal(id, definition->copy());
    }
    inline const List* find_List(size_t& pos) const override{
        if(!definition) return nullptr;
        return definition->find_List(pos);
    }
    inline size_t length() const{
        if(!definition) return 0;
        return definition->length();
    }

    void get_free_helper(u_sS_ID& free, u_sS_ID& scoped, const bool& in_quantifier) const override;
    void get_bounded_helper(u_sS_ID& bounded, const bool& in_quantifier) const override;
    void bounded_free_helper(u_sS_ID& free, u_sS_ID& bounded, u_sS_ID& scoped, const bool& in_quantifier) const override;
    bool is_free_helper(const Symbol_ID& input, u_sS_ID& scoped, const bool& in_quantifier) const override;
    bool is_bounded_helper(const Symbol_ID& input, const bool& in_quantifier) const override;

    // vu_pR generate_rule() const;
    // inline sR_Tc_i find_rule() const{ return ::find_rule(enum_to_string(sub_type()), std::move(generate_rule()));}
    // inline operator string() const override{ return enum_to_string(sub_type());}
};

