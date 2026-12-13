#pragma once

#include <cstddef>
#include <string>
#include <string_view>

class MappedFile {
public:
    MappedFile() = default;
    explicit MappedFile(const std::string& file_path);
    MappedFile(const MappedFile&) = delete;
    MappedFile(MappedFile&& other) noexcept;
    ~MappedFile();

    MappedFile& operator=(const MappedFile&) = delete;
    MappedFile& operator=(MappedFile&& other) noexcept;

    bool is_valid() const;
    const char* data() const;
    size_t size() const;
    std::string_view view() const;

private:
    const char* mapped_data_ = nullptr;
    size_t file_size_ = 0;
};
