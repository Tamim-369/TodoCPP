#!/bin/bash

set -e

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

echo -e "${YELLOW}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
echo -e "${YELLOW}   🗑️  Todo CLI Uninstaller${NC}"
echo -e "${YELLOW}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
echo ""

# Remove binary
if [ -f "/usr/local/bin/todo" ]; then
    echo "Removing /usr/local/bin/todo..."
    sudo rm /usr/local/bin/todo
    echo -e "${GREEN}✅ Binary removed${NC}"
else
    echo -e "${YELLOW}⚠️  Binary not found at /usr/local/bin/todo${NC}"
fi

# Ask about data
echo ""
echo "Your todo data is stored at ~/.todocpp/todos.json"
read -p "Do you want to remove your todo data? (y/N): " -n 1 -r
echo ""
if [[ $REPLY =~ ^[Yy]$ ]]; then
    if [ -d "$HOME/.todocpp" ]; then
        rm -rf "$HOME/.todocpp"
        echo -e "${GREEN}✅ Data removed${NC}"
    else
        echo -e "${YELLOW}⚠️  Data directory not found${NC}"
    fi
else
    echo "📝 Keeping your todo data at ~/.todocpp"
fi

echo ""
echo -e "${GREEN}✅ Uninstall complete!${NC}"
echo ""
echo "Thanks for trying Todo CLI!"
echo "Feedback welcome at: https://github.com/Tamim-369/TodoCLI/issues"