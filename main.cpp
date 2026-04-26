#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <cstring>
#include <ctime>
#include <algorithm>

using namespace std;

// Simple File System (Console Version)
const int BLOCK_SIZE = 4096;
const int MAX_FILES = 100;

struct File {
    int id;
    string name;
    bool isDirectory;
    int size;
    string content;
    int parentDir;
    time_t created;
};

class SimpleFileSystem {
private:
    map<int, File> files;
    int nextId;
    int currentDir;
    
public:
    SimpleFileSystem() : nextId(1), currentDir(0) {
        // Create root directory
        File root;
        root.id = 0;
        root.name = "/";
        root.isDirectory = true;
        root.size = 0;
        root.parentDir = -1;
        root.created = time(nullptr);
        files[0] = root;
    }
    
    void createFile(string name) {
        // Check if file already exists
        map<int, File>::iterator it;
        for (it = files.begin(); it != files.end(); ++it) {
            if (it->second.name == name && it->second.parentDir == currentDir) {
                cout << "File already exists!\n";
                return;
            }
        }
        
        File newFile;
        newFile.id = nextId++;
        newFile.name = name;
        newFile.isDirectory = false;
        newFile.size = 0;
        newFile.parentDir = currentDir;
        newFile.created = time(nullptr);
        files[newFile.id] = newFile;
        
        cout << "File created: " << name << "\n";
    }
    
    void createDirectory(string name) {
        map<int, File>::iterator it;
        for (it = files.begin(); it != files.end(); ++it) {
            if (it->second.name == name && it->second.parentDir == currentDir) {
                cout << "Directory already exists!\n";
                return;
            }
        }
        
        File newDir;
        newDir.id = nextId++;
        newDir.name = name;
        newDir.isDirectory = true;
        newDir.size = 0;
        newDir.parentDir = currentDir;
        newDir.created = time(nullptr);
        files[newDir.id] = newDir;
        
        cout << "Directory created: " << name << "\n";
    }
    
    void writeFile(string name, string content) {
        map<int, File>::iterator it;
        for (it = files.begin(); it != files.end(); ++it) {
            if (it->second.name == name && it->second.parentDir == currentDir && !it->second.isDirectory) {
                it->second.content = content;
                it->second.size = content.length();
                cout << "Written " << content.length() << " bytes to " << name << "\n";
                return;
            }
        }
        cout << "File not found!\n";
    }
    
    void readFile(string name) {
        map<int, File>::iterator it;
        for (it = files.begin(); it != files.end(); ++it) {
            if (it->second.name == name && it->second.parentDir == currentDir && !it->second.isDirectory) {
                cout << "\n--- Content of " << name << " ---\n";
                cout << it->second.content << "\n";
                cout << "--- End of file ---\n\n";
                return;
            }
        }
        cout << "File not found!\n";
    }
    
    void deleteItem(string name) {
        map<int, File>::iterator it;
        for (it = files.begin(); it != files.end(); ++it) {
            if (it->second.name == name && it->second.parentDir == currentDir) {
                files.erase(it);
                cout << "Deleted: " << name << "\n";
                return;
            }
        }
        cout << "Item not found!\n";
    }
    
    void listDirectory() {
        cout << "\n=== Current Directory ===\n";
        cout << "ID\tType\tName\t\tSize\n";
        cout << "----------------------------------------\n";
        
        map<int, File>::iterator it;
        for (it = files.begin(); it != files.end(); ++it) {
            if (it->second.parentDir == currentDir) {
                cout << it->second.id << "\t";
                cout << (it->second.isDirectory ? "DIR" : "FILE") << "\t";
                cout << it->second.name;
                
                if (!it->second.isDirectory) {
                    cout << "\t\t" << it->second.size << " bytes";
                }
                cout << "\n";
            }
        }
        cout << "----------------------------------------\n\n";
    }
    
    void changeDirectory(string name) {
        if (name == "..") {
            // Go to parent
            map<int, File>::iterator it = files.find(currentDir);
            if (it != files.end()) {
                currentDir = it->second.parentDir;
                cout << "Moved to parent directory\n";
            }
        } else {
            // Go to subdirectory
            map<int, File>::iterator it;
            for (it = files.begin(); it != files.end(); ++it) {
                if (it->second.name == name && it->second.parentDir == currentDir && it->second.isDirectory) {
                    currentDir = it->second.id;
                    cout << "Moved to: " << name << "\n";
                    return;
                }
            }
            cout << "Directory not found!\n";
        }
    }
    
    void showStats() {
        int totalFiles = 0;
        int totalDirs = 0;
        int totalSize = 0;
        
        map<int, File>::iterator it;
        for (it = files.begin(); it != files.end(); ++it) {
            if (it->second.isDirectory) {
                totalDirs++;
            } else {
                totalFiles++;
                totalSize += it->second.size;
            }
        }
        
        cout << "\n=== File System Statistics ===\n";
        cout << "Total Directories: " << totalDirs << "\n";
        cout << "Total Files: " << totalFiles << "\n";
        cout << "Total Data: " << totalSize << " bytes\n";
        cout << "==============================\n\n";
    }
    
    void showHelp() {
        cout << "\n=== Commands ===\n";
        cout << "create <name>           - Create a file\n";
        cout << "mkdir <name>            - Create a directory\n";
        cout << "write <file> <text>     - Write to a file\n";
        cout << "read <file>             - Read a file\n";
        cout << "delete <name>           - Delete file/directory\n";
        cout << "ls                      - List directory\n";
        cout << "cd <name>               - Change directory\n";
        cout << "cd ..                   - Go to parent\n";
        cout << "stats                   - Show statistics\n";
        cout << "help                    - Show this help\n";
        cout << "exit                    - Exit program\n";
        cout << "========================\n\n";
    }
};

int main() {
    SimpleFileSystem fs;
    string command, arg1, arg2;
    
    cout << "\n╔═══════════════════════════════════════╗\n";
    cout << "║   Best Fit File System (Console)     ║\n";
    cout << "║   Type 'help' for commands           ║\n";
    cout << "╚═══════════════════════════════════════╝\n\n";
    
    // Create some demo files
    fs.createDirectory("Documents");
    fs.createDirectory("Pictures");
    fs.createFile("readme.txt");
    fs.writeFile("readme.txt", "Welcome to Best Fit File System!\nThis is a demo file.");
    
    while (true) {
        cout << "> ";
        cin >> command;
        
        if (command == "create") {
            cin >> arg1;
            fs.createFile(arg1);
        }
        else if (command == "mkdir") {
            cin >> arg1;
            fs.createDirectory(arg1);
        }
        else if (command == "write") {
            cin >> arg1;
            cin.ignore();
            getline(cin, arg2);
            fs.writeFile(arg1, arg2);
        }
        else if (command == "read") {
            cin >> arg1;
            fs.readFile(arg1);
        }
        else if (command == "delete") {
            cin >> arg1;
            fs.deleteItem(arg1);
        }
        else if (command == "ls") {
            fs.listDirectory();
        }
        else if (command == "cd") {
            cin >> arg1;
            fs.changeDirectory(arg1);
        }
        else if (command == "stats") {
            fs.showStats();
        }
        else if (command == "help") {
            fs.showHelp();
        }
        else if (command == "exit") {
            cout << "Goodbye!\n";
            break;
        }
        else {
            cout << "Unknown command. Type 'help' for available commands.\n";
        }
    }
    
    return 0;
}