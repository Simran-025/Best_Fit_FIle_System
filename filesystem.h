#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <memory>
#include <cstring>
#include <algorithm>
#include <fstream>
#include <ctime>
#include <cstdint>
#include <climits>

namespace FileSystem {

// Constants
constexpr size_t BLOCK_SIZE = 4096;      // 4KB blocks
constexpr size_t MAX_FILENAME = 255;
constexpr size_t MAX_FILES = 1024;

// Block status flags
enum class BlockStatus {
    FREE,
    ALLOCATED,
    RESERVED,
    CORRUPT
};

// File permissions
enum class FilePermission {
    READ = 1 << 0,
    WRITE = 1 << 1,
    EXECUTE = 1 << 2,
    READ_WRITE = READ | WRITE,
    ALL = READ | WRITE | EXECUTE
};

// File type
enum class FileType {
    REGULAR,
    DIRECTORY,
    SYMLINK,
    DEVICE
};

// File metadata structure
struct FileMetadata {
    uint32_t id;
    std::string name;
    FileType type;
    FilePermission permissions;
    uint32_t size;
    uint32_t owner_id;
    uint32_t group_id;
    time_t created_time;
    time_t modified_time;
    time_t accessed_time;
    std::vector<uint32_t> blocks;
    uint32_t parent_directory;
    
    FileMetadata() : id(0), type(FileType::REGULAR), 
                     permissions(FilePermission::READ_WRITE),
                     size(0), owner_id(0), group_id(0),
                     created_time(0), modified_time(0), 
                     accessed_time(0), parent_directory(0) {}
};

// Block allocation structure
struct Block {
    uint32_t index;
    BlockStatus status;
    uint32_t file_id;
    uint32_t next_block;
    uint8_t data[BLOCK_SIZE];
    
    Block() : index(0), status(BlockStatus::FREE), 
              file_id(0), next_block(0) {
        memset(data, 0, BLOCK_SIZE);
    }
};

// Best Fit Allocator
class BestFitAllocator {
private:
    struct FreeBlock {
        uint32_t start;
        uint32_t size;
        
        FreeBlock(uint32_t s, uint32_t sz) : start(s), size(sz) {}
        
        bool operator<(const FreeBlock& other) const {
            return start < other.start;
        }
    };
    
    std::vector<FreeBlock> free_list;
    uint32_t total_blocks;
    
    void mergeAdjacent() {
        std::sort(free_list.begin(), free_list.end());
        
        for (size_t i = 0; i + 1 < free_list.size(); ) {
            if (free_list[i].start + free_list[i].size == free_list[i + 1].start) {
                free_list[i].size += free_list[i + 1].size;
                free_list.erase(free_list.begin() + i + 1);
            } else {
                ++i;
            }
        }
    }
    
public:
    BestFitAllocator(uint32_t total) : total_blocks(total) {
        if (total > 0) {
            free_list.emplace_back(0, total_blocks);
        }
    }
    
    std::vector<uint32_t> allocate(uint32_t num_blocks) {
        std::vector<uint32_t> allocated;
        
        if (num_blocks == 0 || free_list.empty()) return allocated;
        
        int best_idx = -1;
        uint32_t best_size = UINT32_MAX;
        
        for (size_t i = 0; i < free_list.size(); ++i) {
            if (free_list[i].size >= num_blocks && free_list[i].size < best_size) {
                best_size = free_list[i].size;
                best_idx = i;
            }
        }
        
        if (best_idx == -1) return allocated;
        
        FreeBlock& block = free_list[best_idx];
        
        for (uint32_t i = 0; i < num_blocks; ++i) {
            allocated.push_back(block.start + i);
        }
        
        if (block.size > num_blocks) {
            block.start += num_blocks;
            block.size -= num_blocks;
        } else {
            free_list.erase(free_list.begin() + best_idx);
        }
        
        return allocated;
    }
    
    void deallocate(const std::vector<uint32_t>& blocks) {
        if (blocks.empty()) return;
        
        std::vector<uint32_t> sorted_blocks = blocks;
        std::sort(sorted_blocks.begin(), sorted_blocks.end());
        
        uint32_t start = sorted_blocks[0];
        uint32_t size = 1;
        
        for (size_t i = 1; i < sorted_blocks.size(); ++i) {
            if (sorted_blocks[i] == sorted_blocks[i-1] + 1) {
                size++;
            } else {
                free_list.emplace_back(start, size);
                start = sorted_blocks[i];
                size = 1;
            }
        }
        free_list.emplace_back(start, size);
        
        mergeAdjacent();
    }
    
    void printFreeList() const {
        std::cout << "Free List (Best Fit Allocator):\n";
        for (const auto& block : free_list) {
            std::cout << "  Start: " << block.start 
                      << ", Size: " << block.size << " blocks\n";
        }
    }
    
    uint32_t getFreeSpace() const {
        uint32_t total = 0;
        for (const auto& block : free_list) {
            total += block.size;
        }
        return total;
    }
    
    bool isFull() const { return free_list.empty(); }
};

// Main File System Class
class FileSystem {
private:
    std::string disk_image_path;
    std::vector<Block> blocks;
    std::map<uint32_t, FileMetadata> files;
    BestFitAllocator allocator;
    uint32_t next_file_id;
    uint32_t root_directory_id;
    
    bool writeToBlocks(const std::vector<uint32_t>& block_indices, 
                       const void* data, size_t size) {
        size_t offset = 0;
        for (size_t i = 0; i < block_indices.size() && offset < size; ++i) {
            size_t copy_size = std::min(BLOCK_SIZE, size - offset);
            memcpy(blocks[block_indices[i]].data, 
                   static_cast<const uint8_t*>(data) + offset, 
                   copy_size);
            offset += copy_size;
        }
        return offset == size;
    }
    
    bool readFromBlocks(const std::vector<uint32_t>& block_indices,
                        void* data, size_t size) {
        size_t offset = 0;
        for (size_t i = 0; i < block_indices.size() && offset < size; ++i) {
            size_t copy_size = std::min(BLOCK_SIZE, size - offset);
            memcpy(static_cast<uint8_t*>(data) + offset,
                   blocks[block_indices[i]].data,
                   copy_size);
            offset += copy_size;
        }
        return offset == size;
    }
    
    void freeFileBlocks(const std::vector<uint32_t>& blocks_to_free) {
        for (uint32_t block_idx : blocks_to_free) {
            if (block_idx < blocks.size()) {
                blocks[block_idx].status = BlockStatus::FREE;
                blocks[block_idx].file_id = 0;
            }
        }
        allocator.deallocate(blocks_to_free);
    }
    
    bool isValidFileName(const std::string& name) {
        return !name.empty() && name.length() <= MAX_FILENAME &&
               name.find('/') == std::string::npos;
    }
    
    uint32_t findFile(const std::string& name, uint32_t parent_dir) {
        for (const auto& [id, metadata] : files) {
            if (metadata.name == name && metadata.parent_directory == parent_dir) {
                return id;
            }
        }
        return 0;
    }
    
public:
    FileSystem() : allocator(0), next_file_id(1), root_directory_id(0) {}
    
    bool initialize(size_t total_blocks, const std::string& image_path = "") {
        disk_image_path = image_path;
        
        blocks.resize(total_blocks);
        for (size_t i = 0; i < total_blocks; ++i) {
            blocks[i].index = i;
            blocks[i].status = BlockStatus::FREE;
        }
        
        allocator = BestFitAllocator(total_blocks);
        
        FileMetadata root;
        root.id = next_file_id++;
        root.name = "/";
        root.type = FileType::DIRECTORY;
        root.permissions = FilePermission::ALL;
        root.parent_directory = 0;
        root.created_time = time(nullptr);
        root.modified_time = root.created_time;
        
        files[root.id] = root;
        root_directory_id = root.id;
        
        return true;
    }
    
    bool createFile(const std::string& name, uint32_t parent_dir = 0) {
        if (!isValidFileName(name)) return false;
        if (findFile(name, parent_dir) != 0) return false;
        if (files.size() >= MAX_FILES) return false;
        
        FileMetadata new_file;
        new_file.id = next_file_id++;
        new_file.name = name;
        new_file.type = FileType::REGULAR;
        new_file.permissions = FilePermission::READ_WRITE;
        new_file.parent_directory = parent_dir;
        new_file.created_time = time(nullptr);
        new_file.modified_time = new_file.created_time;
        new_file.accessed_time = new_file.created_time;
        
        files[new_file.id] = new_file;
        return true;
    }
    
    bool createDirectory(const std::string& name, uint32_t parent_dir = 0) {
        if (!isValidFileName(name)) return false;
        if (findFile(name, parent_dir) != 0) return false;
        
        FileMetadata new_dir;
        new_dir.id = next_file_id++;
        new_dir.name = name;
        new_dir.type = FileType::DIRECTORY;
        new_dir.permissions = FilePermission::ALL;
        new_dir.parent_directory = parent_dir;
        new_dir.created_time = time(nullptr);
        new_dir.modified_time = new_dir.created_time;
        
        files[new_dir.id] = new_dir;
        return true;
    }
    
    bool writeFile(uint32_t file_id, const void* data, size_t size) {
        auto it = files.find(file_id);
        if (it == files.end() || it->second.type != FileType::REGULAR) return false;
        
        FileMetadata& file = it->second;
        
        if (!file.blocks.empty()) {
            freeFileBlocks(file.blocks);
            file.blocks.clear();
        }
        
        uint32_t num_blocks = (size + BLOCK_SIZE - 1) / BLOCK_SIZE;
        auto new_blocks = allocator.allocate(num_blocks);
        
        if (new_blocks.empty()) return false;
        
        for (uint32_t block_idx : new_blocks) {
            blocks[block_idx].status = BlockStatus::ALLOCATED;
            blocks[block_idx].file_id = file_id;
        }
        
        if (!writeToBlocks(new_blocks, data, size)) {
            freeFileBlocks(new_blocks);
            return false;
        }
        
        file.blocks = new_blocks;
        file.size = size;
        file.modified_time = time(nullptr);
        file.accessed_time = file.modified_time;
        
        return true;
    }
    
    bool readFile(uint32_t file_id, void* data, size_t max_size) {
        auto it = files.find(file_id);
        if (it == files.end() || it->second.type != FileType::REGULAR) return false;
        
        FileMetadata& file = it->second;
        size_t read_size = std::min(file.size, max_size);
        
        if (!readFromBlocks(file.blocks, data, read_size)) return false;
        
        file.accessed_time = time(nullptr);
        return true;
    }
    
    bool deleteFile(uint32_t file_id) {
        auto it = files.find(file_id);
        if (it == files.end() || file_id == root_directory_id) return false;
        
        if (!it->second.blocks.empty()) {
            freeFileBlocks(it->second.blocks);
        }
        
        files.erase(it);
        return true;
    }
    
    void getFilesInDirectory(uint32_t dir_id, std::map<uint32_t, FileMetadata>& result) {
        result.clear();
        for (const auto& [id, metadata] : files) {
            if (metadata.parent_directory == dir_id) {
                result[id] = metadata;
            }
        }
    }
    
    FileMetadata* getFileInfo(uint32_t file_id) {
        auto it = files.find(file_id);
        if (it != files.end()) {
            return &it->second;
        }
        return nullptr;
    }
    
    void defragment() {
        std::vector<std::pair<uint32_t, uint32_t>> file_blocks;
        for (auto& [id, file] : files) {
            if (!file.blocks.empty()) {
                for (uint32_t block_idx : file.blocks) {
                    file_blocks.emplace_back(block_idx, id);
                }
            }
        }
        
        std::sort(file_blocks.begin(), file_blocks.end());
        
        uint32_t current_block = 0;
        std::map<uint32_t, std::vector<uint32_t>> new_allocations;
        
        for (auto& [old_idx, file_id] : file_blocks) {
            new_allocations[file_id].push_back(current_block++);
        }
        
        for (auto& [file_id, new_blocks] : new_allocations) {
            FileMetadata& file = files[file_id];
            std::vector<uint8_t> data(file.size);
            readFromBlocks(file.blocks, data.data(), file.size);
            writeToBlocks(new_blocks, data.data(), file.size);
            
            for (uint32_t block_idx : new_blocks) {
                blocks[block_idx].status = BlockStatus::ALLOCATED;
                blocks[block_idx].file_id = file_id;
            }
            
            freeFileBlocks(file.blocks);
            file.blocks = new_blocks;
        }
        
        allocator = BestFitAllocator(blocks.size());
        for (uint32_t i = current_block; i < blocks.size(); ++i) {
            std::vector<uint32_t> free_block = {i};
            allocator.deallocate(free_block);
        }
    }
    
    bool saveToDisk(const std::string& path) {
        std::ofstream outfile(path, std::ios::binary);
        if (!outfile) return false;
        
        size_t total_blocks = blocks.size();
        outfile.write(reinterpret_cast<const char*>(&total_blocks), sizeof(total_blocks));
        outfile.write(reinterpret_cast<const char*>(&next_file_id), sizeof(next_file_id));
        
        size_t file_count = files.size();
        outfile.write(reinterpret_cast<const char*>(&file_count), sizeof(file_count));
        
        for (const auto& [id, metadata] : files) {
            size_t name_len = metadata.name.length();
            outfile.write(reinterpret_cast<const char*>(&name_len), sizeof(name_len));
            outfile.write(metadata.name.c_str(), name_len);
            outfile.write(reinterpret_cast<const char*>(&metadata.id), sizeof(metadata.id));
            outfile.write(reinterpret_cast<const char*>(&metadata.type), sizeof(metadata.type));
            outfile.write(reinterpret_cast<const char*>(&metadata.permissions), sizeof(metadata.permissions));
            outfile.write(reinterpret_cast<const char*>(&metadata.size), sizeof(metadata.size));
            outfile.write(reinterpret_cast<const char*>(&metadata.owner_id), sizeof(metadata.owner_id));
            outfile.write(reinterpret_cast<const char*>(&metadata.group_id), sizeof(metadata.group_id));
            outfile.write(reinterpret_cast<const char*>(&metadata.created_time), sizeof(metadata.created_time));
            outfile.write(reinterpret_cast<const char*>(&metadata.modified_time), sizeof(metadata.modified_time));
            outfile.write(reinterpret_cast<const char*>(&metadata.accessed_time), sizeof(metadata.accessed_time));
            outfile.write(reinterpret_cast<const char*>(&metadata.parent_directory), sizeof(metadata.parent_directory));
            
            size_t blocks_count = metadata.blocks.size();
            outfile.write(reinterpret_cast<const char*>(&blocks_count), sizeof(blocks_count));
            outfile.write(reinterpret_cast<const char*>(metadata.blocks.data()), blocks_count * sizeof(uint32_t));
        }
        
        for (const auto& block : blocks) {
            outfile.write(reinterpret_cast<const char*>(&block), sizeof(block));
        }
        
        outfile.close();
        return true;
    }
    
    bool loadFromDisk(const std::string& path) {
        std::ifstream infile(path, std::ios::binary);
        if (!infile) return false;
        
        size_t total_blocks;
        infile.read(reinterpret_cast<char*>(&total_blocks), sizeof(total_blocks));
        infile.read(reinterpret_cast<char*>(&next_file_id), sizeof(next_file_id));
        
        size_t file_count;
        infile.read(reinterpret_cast<char*>(&file_count), sizeof(file_count));
        
        files.clear();
        for (size_t i = 0; i < file_count; ++i) {
            FileMetadata metadata;
            size_t name_len;
            infile.read(reinterpret_cast<char*>(&name_len), sizeof(name_len));
            std::vector<char> name_buf(name_len + 1, 0);
            infile.read(name_buf.data(), name_len);
            metadata.name = std::string(name_buf.data());
            
            infile.read(reinterpret_cast<char*>(&metadata.id), sizeof(metadata.id));
            infile.read(reinterpret_cast<char*>(&metadata.type), sizeof(metadata.type));
            infile.read(reinterpret_cast<char*>(&metadata.permissions), sizeof(metadata.permissions));
            infile.read(reinterpret_cast<char*>(&metadata.size), sizeof(metadata.size));
            infile.read(reinterpret_cast<char*>(&metadata.owner_id), sizeof(metadata.owner_id));
            infile.read(reinterpret_cast<char*>(&metadata.group_id), sizeof(metadata.group_id));
            infile.read(reinterpret_cast<char*>(&metadata.created_time), sizeof(metadata.created_time));
            infile.read(reinterpret_cast<char*>(&metadata.modified_time), sizeof(metadata.modified_time));
            infile.read(reinterpret_cast<char*>(&metadata.accessed_time), sizeof(metadata.accessed_time));
            infile.read(reinterpret_cast<char*>(&metadata.parent_directory), sizeof(metadata.parent_directory));
            
            size_t blocks_count;
            infile.read(reinterpret_cast<char*>(&blocks_count), sizeof(blocks_count));
            metadata.blocks.resize(blocks_count);
            infile.read(reinterpret_cast<char*>(metadata.blocks.data()), blocks_count * sizeof(uint32_t));
            
            files[metadata.id] = metadata;
        }
        
        blocks.resize(total_blocks);
        for (size_t i = 0; i < total_blocks; ++i) {
            infile.read(reinterpret_cast<char*>(&blocks[i]), sizeof(Block));
        }
        
        allocator = BestFitAllocator(total_blocks);
        for (size_t i = 0; i < total_blocks; ++i) {
            if (blocks[i].status != BlockStatus::ALLOCATED) {
                std::vector<uint32_t> free_block = {static_cast<uint32_t>(i)};
                allocator.deallocate(free_block);
            }
        }
        
        root_directory_id = 1;
        infile.close();
        return true;
    }
    
    uint32_t getTotalBlocks() const { return blocks.size(); }
    uint32_t getUsedBlocks() const { return blocks.size() - allocator.getFreeSpace(); }
    uint32_t getFreeBlocks() const { return allocator.getFreeSpace(); }
    size_t getFileCount() const { return files.size(); }
    size_t getDirectoryCount() const { 
        size_t count = 0;
        for (const auto& [id, file] : files) {
            if (file.type == FileType::DIRECTORY) count++;
        }
        return count;
    }
    
    uint32_t getRootDirectoryId() const { return root_directory_id; }
};

} // namespace FileSystem

#endif // FILESYSTEM_H