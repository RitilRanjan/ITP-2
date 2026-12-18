#include "lexer.h"
class node;
class non_terminal;
using p_n__N_ = pair<const non_terminal*, const node*>;
using u_mS_ID_n_ = unordered_map<Symbol_ID, const node*>;

using u_pN = unique_ptr<node>;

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
    inline virtual u_pN copy() const = 0;
    inline virtual const List* find_List(size_t& pos) const{
        --pos;
        return nullptr;
    }
    inline virtual const tokens& type() const = 0;

    inline virtual const Symbol_ID& first_child_symbol() const = 0;
    inline virtual void get_free_helper(u_sS_ID& free, u_sS_ID& scoped) const = 0;
    inline u_sS_ID get_free() const{
        u_sS_ID free;
        u_sS_ID scoped;
        bool in_quantifier = false;
        get_free_helper(free, scoped);
        return free;
    }
    inline virtual void get_bounded_helper(u_sS_ID& bounded) const{}
    inline u_sS_ID get_bounded() const{
        u_sS_ID bounded;
        bool in_quantifier = false;
        get_bounded_helper(bounded);
        return bounded;
    }
    inline virtual void bounded_free_helper(u_sS_ID& free, u_sS_ID& bounded, u_sS_ID& scoped) const = 0;
    inline pu_sS_IDu_sS_ID bounded_free() const{
        u_sS_ID free, bounded;
        u_sS_ID scoped;
        bool in_quantifier = false;
        bounded_free_helper(free, bounded, scoped);
        return {free, bounded};
    }
    inline virtual bool is_free(const Symbol_ID& input) const = 0;
    inline virtual bool is_bounded(const Symbol_ID& input) const{ return false;}

    inline virtual const node* find(const Symbol_ID& input, size_t& pos) const = 0;
    inline virtual const non_terminal* parent(const node* const input) const{ return nullptr;}
    inline virtual p_n__N_ parent(const Symbol_ID& input, size_t& pos) const{ return {nullptr, this};}
    // inline virtual void placeholder_map_helper(const Symbol_ID& input, u_mS_ID_n_& m) const = 0;
    
    virtual ~node() = default;
};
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
    inline const tokens& type() const override{ return symbol().type;}
    inline vS_ID& definition() const{ return symbol().definition;}
    inline vR_ID& LHS_rules() const{ return symbol().LHS_rules;}
    inline Rule_ID& generating_rule() const{ return symbol().generating_rule;}
    inline purpose purpose() const{ return symbol().purpose();}

    inline operator string() const override{ return string(space, ' ') + name();}
    void verify() const override;
    inline u_pN copy() const override{ return make_unique<terminal>(id, space);}

    inline const Symbol_ID& first_child_symbol() const override{ return id;}
    inline void get_free_helper(u_sS_ID& free, u_sS_ID& scoped) const override{
        using enum tokens;
        if(belongs_to(type(), set({V, rV, dV})) && !scoped.contains(this->id)) free.insert(this->id);
    }
    inline void bounded_free_helper(u_sS_ID& free, u_sS_ID& bounded, u_sS_ID& scoped) const override{
        get_free_helper(free, scoped);
        // get_bounded_helper(bounded); It does nothing
    }
    inline bool is_free(const Symbol_ID& input) const override{
        using enum tokens;
        return belongs_to(type(), set({V, rV, dV})) && input == this->id;
    }

    inline const node* find(const Symbol_ID& input, size_t& pos) const override{
        if(input == id){
            if(pos){
                --pos;
                return nullptr;
            }
            else return this;
        }
        return nullptr;
    }
    
};
class List{
  public:
    u_pN val;// must not be empty
    u_pL next = nullptr;// If empty, denotes end of production rule
    List() = default;
    inline List(node* val, List* next = nullptr): val(val), next(next){}
    inline List(node* val, u_pL&& next): val(val), next(std::move(next)){}
    inline List(u_pN&& val, List* next = nullptr): val(std::move(val)), next(next){}
    inline List(u_pN&& val, u_pL&& next): val(std::move(val)), next(std::move(next)){}
    size_t size() const;
    List* end();// u_pL may be better return type
    bool operator==(const List& other) const;

    inline bool is_terminal() const{ return val->is_terminal();}
    Symbol& child_symbol() const;
    inline const tokens& type() const{ return child_symbol().type;}
    inline string& child_name() const{ return child_symbol().name;}
    size_t length() const;

    operator string() const;
    void verify() const;
    u_pL copy() const;
    const List* find_List(size_t& pos) const;
    const List* next_(size_t& pos) const;
    bool placeholder_map(u_mS_ID_n_& answer, vS_ID::const_iterator it, vS_ID::const_iterator end) const;
    void expand() const;
};
class non_terminal: public node{
  public:
    Rule_ID id;
    u_pL definition = nullptr;// Empty only for null production rule of repitition placeholder
    inline non_terminal(const Rule_ID& id, List* definition = {}): id(id), definition(definition){}
    inline non_terminal(const Rule_ID& id, u_pL&& definition): id(id), definition(std::move(definition)){}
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
    inline const tokens& type() const override{ return LHS_symbol().type;}
    inline const ss_t& scoped_var() const{ return rule().scoped_var;}
    // inline vR_ID& LHS_rules() const{ return LHS_symbol().LHS_rules;}
    // inline Rule_ID& generating_rule() const{ return LHS_symbol().generating_rule;}
    // inline List* AST() const{ return LHS_symbol().AST;}

    inline operator string() const override{ return definition ? string(*definition) : "";}
    void verify() const override;
    inline u_pN  copy() const override{
        if(!definition) return make_unique<non_terminal>(id);
        return make_unique<non_terminal>(id, definition->copy());
    }
    inline const List* find_List(size_t& pos) const override{
        if(!definition) return nullptr;
        return definition->find_List(pos);
    }
    inline size_t length() const{
        if(!definition) return 0;
        return definition->length();
    }

    const Symbol_ID& first_child_symbol() const override;
    void get_free_helper(u_sS_ID& free, u_sS_ID& scoped) const override;
    void get_bounded_helper(u_sS_ID& bounded) const override;
    void bounded_free_helper(u_sS_ID& free, u_sS_ID& bounded, u_sS_ID& scoped) const override;
    bool is_free(const Symbol_ID& input) const override;
    bool is_bounded(const Symbol_ID& input) const override;

    const node* find(const Symbol_ID& input, size_t& pos) const override;
    // const node* find(const Symbol_ID& input, size_t& pos) const override{ return nullptr;}
    const non_terminal* parent(const node* const input) const override;
    p_n__N_ parent(const Symbol_ID& input, size_t& pos) const override;
    u_mS_ID_n_ placeholder_map() const;
    // vu_pR generate_rule() const;
    // inline sR_Tc_i find_rule() const{ return ::find_rule(enum_to_string(sub_type()), std::move(generate_rule()));}
    // inline operator string() const override{ return enum_to_string(sub_type());}
};

