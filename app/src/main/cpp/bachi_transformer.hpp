#pragma once
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

namespace bachi::runtime {
class TransformerSession {
public:
    bool load(const std::filesystem::path& path);
    bool generate(const std::vector<std::uint32_t>& prompt, std::size_t max_new,
                  std::vector<std::uint32_t>& output);
    std::size_t vocabulary_size() const noexcept { return vocab_; }
private:
    struct Tensor { std::vector<std::size_t> shape; std::vector<float> data; };
    std::unordered_map<std::string, Tensor> tensors_;
    std::size_t vocab_ = 0, width_ = 0, layers_ = 0, heads_ = 0, context_ = 0;
    const Tensor* tensor(const std::string& name) const;
    bool step(const std::vector<float>& input, std::size_t position,
              std::vector<std::vector<float>>& keys,
              std::vector<std::vector<float>>& values,
              std::vector<float>& logits) const;
};
}
