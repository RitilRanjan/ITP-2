import re
import sys

def format_code(text):
    # 1. Indentation 2 spaces -> 4 spaces
    lines = text.split('\n')
    new_lines = []
    for line in lines:
        m = re.match(r'^( +)(.*)', line)
        if m:
            spaces = len(m.group(1))
            # Assuming current is mostly 2-space indented
            if spaces % 2 == 0:
                new_lines.append((' ' * (spaces * 2)) + m.group(2))
            else:
                new_lines.append(line)
        else:
            new_lines.append(line)
    text = '\n'.join(new_lines)

    # 2. Control structures spacing: if(cond){ instead of if (cond) {
    # Remove space between keyword and (
    text = re.sub(r'\b(if|while|for|switch|catch) \(', r'\1(', text)
    
    # 3. Remove space before {
    text = re.sub(r'\) \{', r'){', text)
    text = re.sub(r'\b(const) \{', r'\1{', text)
    text = re.sub(r'else \{', r'else{', text)
    text = re.sub(r'\} else', r'}else', text)
    text = re.sub(r'do \{', r'do{', text)
    text = re.sub(r'struct (\w+) \{', r'struct \1{', text)
    text = re.sub(r'class (\w+) \{', r'class \1{', text)
    
    # 4. auto& i:definition instead of auto &i : definition
    text = re.sub(r'auto &(\w+) : ', r'auto& \1:', text)
    text = re.sub(r'auto &(\w+):', r'auto& \1:', text)
    
    # 5. Type references: const type& arg -> const type& arg
    text = re.sub(r'const (\w+) &', r'const \1& ', text)
    text = re.sub(r'const size_t &', r'const size_t& ', text)
    
    # Also handle some edge cases
    text = re.sub(r'\}else if\(', r'}else if(', text)
    
    return text

with open("parser.cpp", "r") as f:
    original = f.read()

formatted = format_code(original)

with open("parser.cpp", "w") as f:
    f.write(formatted)

print("Formatting complete")
