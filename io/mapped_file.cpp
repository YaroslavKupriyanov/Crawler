#include "mapped_file.hpp"
#include "crawler_constants.hpp"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

MappedFile::MappedFile(const std::string& file_path) {
    int file_descriptor = open(file_path.c_str(), O_RDONLY);

    if (file_descriptor < 0) {
        return;
    }

    struct stat file_stat{};
    bool valid_stat = (fstat(file_descriptor, &file_stat) == 0);
    bool valid_size = file_stat.st_size > 0 && static_cast<size_t>(file_stat.st_size) <= CrawlerConfig::MAX_FILE_BYTES;

    if (!valid_stat || !valid_size) {
        close(file_descriptor);
        return;
    }

    file_size_ = static_cast<size_t>(file_stat.st_size);
    void* raw_ptr = mmap(nullptr, file_size_, PROT_READ, MAP_PRIVATE, file_descriptor, 0);
    close(file_descriptor);

    if (raw_ptr == MAP_FAILED) {
        file_size_ = 0;
        return;
    }

    // posix_madvise takes one advice per call: OR-ing the two leaves only WILLNEED.
    posix_madvise(raw_ptr, file_size_, POSIX_MADV_SEQUENTIAL);
    posix_madvise(raw_ptr, file_size_, POSIX_MADV_WILLNEED);
    mapped_data_ = static_cast<const char*>(raw_ptr);
}

MappedFile::~MappedFile() {
    if (mapped_data_ != nullptr) {
        munmap(const_cast<char*>(mapped_data_), file_size_);
    }
}

MappedFile::MappedFile(MappedFile&& other) noexcept : mapped_data_(other.mapped_data_), file_size_(other.file_size_) {
    other.mapped_data_ = nullptr;
    other.file_size_ = 0;
}

MappedFile& MappedFile::operator=(MappedFile&& other) noexcept {
    if (this != &other) {
        if (mapped_data_ != nullptr) {
            munmap(const_cast<char*>(mapped_data_), file_size_);
        }
        mapped_data_ = other.mapped_data_;
        file_size_ = other.file_size_;
        other.mapped_data_ = nullptr;
        other.file_size_ = 0;
    }

    return *this;
}

bool MappedFile::is_valid() const { return mapped_data_ != nullptr && file_size_ > 0; }
const char* MappedFile::data() const { return mapped_data_; }
size_t MappedFile::size() const { return file_size_; }
std::string_view MappedFile::view() const { return std::string_view(mapped_data_, file_size_); }
