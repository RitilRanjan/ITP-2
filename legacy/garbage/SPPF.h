#include <bits/stdc++.h>

enum class SPPF_node_type{ SYMBOL, INTERMEDIATE, TERMINAL};
class SPPFNode;
class PackedNode;
using s_pS_N = shared_ptr<SPPFNode>;
using s_pP_N = shared_ptr<PackedNode>;
class SPPFNode{
  protected:
    SPPF_node_type type;
  public:
    SPPFNode(SPPF_node_type type);
    virtual ~SPPFNode();
    SPPF_node_type get_type() const;
    virtual void print_(ostream& os, ui depth = 0) const = 0;
};

class PackedNode{
  public:
    vector<s_pS_N> children;
    PackedNode();
    PackedNode(const vector<s_pS_N>& children);
    void add_child(const s_pS_N& child);
    void print_(ostream& os, ui depth = 0) const;
};

class TerminalNode: public SPPFNode{
  private:
    string token_name;
    ui position;
  public:
    TerminalNode(const string& token_name, ui position);
    const string& get_token() const;
    ui get_position() const;
    void print_(ostream& os, ui depth=0) const override;
};

class SymbolNode: public SPPFNode{
  private:
    string LHS;
    ui left, right;
    vector<s_pP_N> packed_nodes;
  public:
    SymbolNode(const string& LHS, ui left, ui right);
    void add_packed_node(const s_pP_N&);
    vector<s_pP_N>& alternatives();
    void print_(ostream& os, ui depth=0) const override;

};

class IntermediateNode: public SPPFNode{
  private:
    ui state, origin, index;
    vector<s_pP_N> packed_nodes;
  public:
    IntermediateNode(ui state, ui origin, ui index);
    void add_packed_node(const s_pP_N&);
    vector<s_pP_N>& alternatives();
    void print_(ostream& os, ui depth=0) const override;
};

SPPFNode::SPPFNode(SPPF_node_type type): type(type){}
SPPFNode::~SPPFNode(){}
SPPF_node_type SPPFNode::get_type() const{ return type;}

PackedNode::PackedNode(){}
PackedNode::PackedNode(const vector<s_pS_N>& children): children(children){}
void PackedNode::add_child(const s_pS_N& child){ children.push_back(child);}
void PackedNode::print_(ostream& os, ui depth) const{
    for(ui i=0;i<depth;i++) os<<"  ";
    os<<"PackedNode\n";
    for(const auto& child: children) if(child) child->print_(os, depth+1);
}

TerminalNode::TerminalNode(const string& token_name, ui position):
    SPPFNode(SPPF_node_type::TERMINAL), token_name(token_name), position(position){}
const string& TerminalNode::get_token() const{ return token_name;}
ui TerminalNode::get_position() const{ return position;}
void TerminalNode::print_(ostream& os, ui depth) const{
    for(ui i=0;i<depth;i++) os<<"  ";
    os << "TerminalNode(" << token_name << ", position=" << position << ")\n";
}

SymbolNode::SymbolNode(const string& LHS, ui left, ui right):
    SPPFNode(SPPF_node_type::SYMBOL), LHS(LHS), left(left), right(right){}
void SymbolNode::add_packed_node(const s_pP_N& packed){ packed_nodes.push_back(packed);}
vector<s_pP_N>& SymbolNode::alternatives(){ return packed_nodes;}
void SymbolNode::print_(ostream& os, ui depth) const{
    for(ui i=0;i<depth;i++) os<<"  ";
    os << "SymbolNode(" << LHS << " [" << left << "," << right << "]" << ")\n";
    for(const auto& packed: packed_nodes) if(packed) packed->print_(os, depth+1);
}

IntermediateNode::IntermediateNode(ui state, ui origin, ui index):
    SPPFNode(SPPF_node_type::INTERMEDIATE), state(state), origin(origin), index(index){}
void IntermediateNode::add_packed_node(const s_pP_N& packed){ packed_nodes.push_back(packed);}
vector<s_pP_N>& IntermediateNode::alternatives(){ return packed_nodes;}
void IntermediateNode::print_(ostream& os, ui depth) const{
    for(ui i=0;i<depth;i++) os<<"  ";
    os << "IntermediateNode(" << "state=" << state << ", origin=" << origin << ", index=" << index << ")\n";
    for(const auto& packed: packed_nodes) if(packed) packed->print_(os, depth+1);
}