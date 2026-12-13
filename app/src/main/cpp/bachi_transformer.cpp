#include "bachi_transformer.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <string_view>

namespace bachi::runtime {
namespace {
bool read_u32(std::ifstream& f, std::uint32_t& v) {
    unsigned char b[4]{};
    if (!f.read(reinterpret_cast<char*>(b), 4)) return false;
    v = static_cast<std::uint32_t>(b[0]) |
        (static_cast<std::uint32_t>(b[1]) << 8U) |
        (static_cast<std::uint32_t>(b[2]) << 16U) |
        (static_cast<std::uint32_t>(b[3]) << 24U);
    return true;
}
std::string json_string(const std::string& s, const std::string& key) {
    const std::string needle = "\"" + key + "\":\"";
    const auto p = s.find(needle);
    if (p == std::string::npos) return {};
    const auto begin = p + needle.size();
    const auto end = s.find('"', begin);
    return end == std::string::npos ? std::string{} : s.substr(begin, end - begin);
}
bool json_uint(const std::string& s, const std::string& key, std::size_t& out) {
    const std::string needle = "\"" + key + "\":";
    const auto p = s.find(needle);
    if (p == std::string::npos) return false;
    const auto begin = p + needle.size();
    try { out = static_cast<std::size_t>(std::stoull(s.substr(begin))); }
    catch (...) { return false; }
    return true;
}
bool json_shape(const std::string& s, std::vector<std::size_t>& shape) {
    const auto p = s.find("\"shape\":[");
    if (p == std::string::npos) return false;
    auto i = p + 9;
    while (i < s.size() && s[i] != ']') {
        if (s[i] == ',' || s[i] == ' ') { ++i; continue; }
        std::size_t value = 0;
        const auto start = i;
        while (i < s.size() && s[i] >= '0' && s[i] <= '9') ++i;
        if (start == i) return false;
        try { value = static_cast<std::size_t>(std::stoull(s.substr(start, i - start))); }
        catch (...) { return false; }
        if (value == 0 || value > 100000000U) return false;
        shape.push_back(value);
    }
    return i < s.size() && !shape.empty();
}
void layer_norm(const std::vector<float>& x, const float* weight, const float* bias,
                std::vector<float>& y) {
    const float mean = [&] { double s=0; for(float v:x) s+=v; return static_cast<float>(s/x.size()); }();
    double variance = 0;
    for (float v : x) { const double d = static_cast<double>(v - mean); variance += d*d; }
    variance /= static_cast<double>(x.size());
    const float inv = 1.0F / std::sqrt(static_cast<float>(variance) + 1.0e-5F);
    y.resize(x.size());
    for (std::size_t i=0;i<x.size();++i) y[i] = (x[i]-mean)*inv*weight[i]+bias[i];
}
void linear(const std::vector<float>& x, const float* w, const float* b,
            std::size_t out, std::size_t in, std::vector<float>& y) {
    y.resize(out);
    for (std::size_t o=0;o<out;++o) {
        const float* row=w+o*in;
        float sum=b ? b[o] : 0.0F;
        for (std::size_t i=0;i<in;++i) sum += row[i]*x[i];
        y[o]=sum;
    }
}
}

const TransformerSession::Tensor* TransformerSession::tensor(const std::string& name) const {
    const auto it=tensors_.find(name);
    return it==tensors_.end()?nullptr:&it->second;
}

bool TransformerSession::load(const std::filesystem::path& path) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return false;
    const std::streamoff file_size=static_cast<std::streamoff>(f.tellg());
    if (file_size < 16 || file_size > static_cast<std::streamoff>(256ULL*1024ULL*1024ULL)) return false;
    f.seekg(0);
    char magic[8]{};
    if (!f.read(magic,8) || std::memcmp(magic,"BACHIF01",8)!=0) return false;
    std::uint32_t header_len=0;
    if (!read_u32(f,header_len) || header_len==0 || header_len>16U*1024U*1024U) return false;
    std::string header(header_len,'\0');
    if (!f.read(header.data(),static_cast<std::streamsize>(header.size()))) return false;
    if (header.find("\"format\":\"bachi-fp32-bundle-v1\"")==std::string::npos ||
        header.find("\"byte_order\":\"little\"")==std::string::npos) return false;
    const auto marker=header.find("\"tensors\":[");
    if (marker==std::string::npos) return false;
    const auto payload_start=static_cast<std::uint64_t>(12U+header_len);
    if (payload_start > static_cast<std::uint64_t>(file_size)) return false;
    std::unordered_map<std::string,Tensor> loaded;
    std::size_t cursor=marker+11;
    while (cursor<header.size()) {
        const auto begin=header.find('{',cursor);
        if (begin==std::string::npos) break;
        const auto end=header.find('}',begin);
        if (end==std::string::npos) return false;
        const std::string entry=header.substr(begin,end-begin+1);
        const std::string name=json_string(entry,"name");
        const std::string dtype=json_string(entry,"dtype");
        std::size_t offset=0,nbytes=0;
        Tensor t;
        if (name.empty() || dtype!="float32-le" || !json_uint(entry,"offset",offset) ||
            !json_uint(entry,"nbytes",nbytes) || !json_shape(entry,t.shape)) return false;
        std::size_t elements=1;
        for (std::size_t d:t.shape) {
            if (elements>100000000U/d) return false;
            elements*=d;
        }
        if (elements>100000000U/sizeof(float) || nbytes!=elements*sizeof(float) ||
            offset>static_cast<std::size_t>(file_size)-payload_start ||
            nbytes>static_cast<std::size_t>(file_size)-payload_start-offset) return false;
        const auto return_pos=f.tellg();
        f.seekg(static_cast<std::streamoff>(payload_start+offset));
        std::vector<unsigned char> raw(nbytes);
        if (!f.read(reinterpret_cast<char*>(raw.data()),static_cast<std::streamsize>(nbytes))) return false;
        t.data.resize(elements);
        for (std::size_t i=0;i<elements;++i) {
            std::uint32_t bits=static_cast<std::uint32_t>(raw[i*4]) |
                (static_cast<std::uint32_t>(raw[i*4+1])<<8U) |
                (static_cast<std::uint32_t>(raw[i*4+2])<<16U) |
                (static_cast<std::uint32_t>(raw[i*4+3])<<24U);
            std::memcpy(&t.data[i],&bits,sizeof(float));
            if (!std::isfinite(t.data[i])) return false;
        }
        if (!loaded.emplace(name,std::move(t)).second) return false;
        f.seekg(return_pos);
        cursor=end+1;
    }
    auto shape_is=[&](const std::string& n,std::initializer_list<std::size_t> dims) {
        const auto it=loaded.find(n);
        return it!=loaded.end() && it->second.shape==std::vector<std::size_t>(dims);
    };
    if (!shape_is("token_embedding.weight",{512,824}) ||
        !shape_is("position_embedding.weight",{128,824}) ||
        !shape_is("final_norm.weight",{824}) || !shape_is("final_norm.bias",{824}) ||
        !shape_is("lm_bias",{512}) || loaded.size()!=41U) return false;
    for (std::size_t l=0;l<3;++l) {
        const std::string p="blocks."+std::to_string(l)+".";
        if (!shape_is(p+"norm1.weight",{824}) || !shape_is(p+"norm1.bias",{824}) ||
            !shape_is(p+"attn.in_proj_weight",{2472,824}) || !shape_is(p+"attn.in_proj_bias",{2472}) ||
            !shape_is(p+"attn.out_proj.weight",{824,824}) || !shape_is(p+"attn.out_proj.bias",{824}) ||
            !shape_is(p+"norm2.weight",{824}) || !shape_is(p+"norm2.bias",{824}) ||
            !shape_is(p+"ff.0.weight",{3296,824}) || !shape_is(p+"ff.0.bias",{3296}) ||
            !shape_is(p+"ff.2.weight",{824,3296}) || !shape_is(p+"ff.2.bias",{824})) return false;
    }
    tensors_.swap(loaded);
    vocab_=512; width_=824; layers_=3; heads_=8; context_=128;
    return true;
}

bool TransformerSession::step(const std::vector<float>& embedding, std::size_t position,
    std::vector<std::vector<float>>& keys, std::vector<std::vector<float>>& values,
    std::vector<float>& logits) const {
    if (position>=context_ || embedding.size()!=width_) return false;
    std::vector<float> x=embedding, norm, qkv, attended, projected, ff1, ff2;
    const auto* pos=tensor("position_embedding.weight");
    for (std::size_t i=0;i<width_;++i) x[i]+=pos->data[position*width_+i];
    const std::size_t head_dim=width_/heads_;
    for (std::size_t l=0;l<layers_;++l) {
        const std::string p="blocks."+std::to_string(l)+".";
        const auto* n1w=tensor(p+"norm1.weight"); const auto* n1b=tensor(p+"norm1.bias");
        const auto* iqw=tensor(p+"attn.in_proj_weight"); const auto* iqb=tensor(p+"attn.in_proj_bias");
        layer_norm(x,n1w->data.data(),n1b->data.data(),norm);
        linear(norm,iqw->data.data(),iqb->data.data(),3U*width_,width_,qkv);
        auto& key_cache=keys[l]; auto& value_cache=values[l];
        key_cache.insert(key_cache.end(),qkv.begin()+static_cast<std::ptrdiff_t>(width_),
                         qkv.begin()+static_cast<std::ptrdiff_t>(2U*width_));
        value_cache.insert(value_cache.end(),qkv.begin()+static_cast<std::ptrdiff_t>(2U*width_),qkv.end());
        attended.assign(width_,0.0F);
        std::vector<float> scores(position+1U);
        for (std::size_t h=0;h<heads_;++h) {
            float maximum=-std::numeric_limits<float>::infinity();
            for (std::size_t t=0;t<=position;++t) {
                double dot=0;
                for (std::size_t d=0;d<head_dim;++d)
                    dot+=static_cast<double>(qkv[h*head_dim+d])*key_cache[t*width_+h*head_dim+d];
                scores[t]=static_cast<float>(dot/std::sqrt(static_cast<double>(head_dim)));
                maximum=std::max(maximum,scores[t]);
            }
            double denom=0;
            for (float& s:scores) { s=std::exp(s-maximum); denom+=s; }
            for (std::size_t t=0;t<=position;++t) {
                const float probability=static_cast<float>(scores[t]/denom);
                for (std::size_t d=0;d<head_dim;++d)
                    attended[h*head_dim+d]+=probability*value_cache[t*width_+h*head_dim+d];
            }
        }
        const auto* opw=tensor(p+"attn.out_proj.weight"); const auto* opb=tensor(p+"attn.out_proj.bias");
        linear(attended,opw->data.data(),opb->data.data(),width_,width_,projected);
        for (std::size_t i=0;i<width_;++i) x[i]+=projected[i];
        const auto* n2w=tensor(p+"norm2.weight"); const auto* n2b=tensor(p+"norm2.bias");
        layer_norm(x,n2w->data.data(),n2b->data.data(),norm);
        const auto* f1w=tensor(p+"ff.0.weight"); const auto* f1b=tensor(p+"ff.0.bias");
        linear(norm,f1w->data.data(),f1b->data.data(),4U*width_,width_,ff1);
        constexpr float inv_sqrt2=0.7071067811865475F;
        for (float& v:ff1) v=0.5F*v*(1.0F+std::erf(v*inv_sqrt2));
        const auto* f2w=tensor(p+"ff.2.weight"); const auto* f2b=tensor(p+"ff.2.bias");
        linear(ff1,f2w->data.data(),f2b->data.data(),width_,4U*width_,ff2);
        for (std::size_t i=0;i<width_;++i) x[i]+=ff2[i];
    }
    layer_norm(x,tensor("final_norm.weight")->data.data(),
               tensor("final_norm.bias")->data.data(),norm);
    const auto* emb=tensor("token_embedding.weight");
    const auto* bias=tensor("lm_bias");
    logits.resize(vocab_);
    for (std::size_t token=0;token<vocab_;++token) {
        double sum=bias->data[token];
        const float* row=emb->data.data()+token*width_;
        for (std::size_t i=0;i<width_;++i) sum+=static_cast<double>(row[i])*norm[i];
        logits[token]=static_cast<float>(sum);
    }
    return true;
}

bool TransformerSession::generate(const std::vector<std::uint32_t>& prompt,std::size_t max_new,
                                  std::vector<std::uint32_t>& output) {
    if (tensors_.empty() || prompt.empty() || max_new==0 || max_new>128) return false;
    const std::size_t start=prompt.size()>context_?prompt.size()-context_:0;
    std::vector<std::uint32_t> tokens(prompt.begin()+static_cast<std::ptrdiff_t>(start),prompt.end());
    std::vector<std::vector<float>> keys(layers_),values(layers_);
    std::vector<float> logits;
    for (std::size_t i=0;i<tokens.size();++i) {
        if (tokens[i]>=vocab_) return false;
        const auto* emb=tensor("token_embedding.weight");
        std::vector<float> x(width_);
        std::copy_n(emb->data.data()+static_cast<std::size_t>(tokens[i])*width_,width_,x.data());
        if (!step(x,i,keys,values,logits)) return false;
    }
    output.clear(); output.reserve(max_new);
    for (std::size_t n=0;n<max_new;++n) {
        const auto best=std::max_element(logits.begin(),logits.end());
        const auto next=static_cast<std::uint32_t>(std::distance(logits.begin(),best));
        output.push_back(next);
        if (tokens.size()>=context_) {
            // Rebuild the bounded cache so position embeddings remain aligned.
            tokens.erase(tokens.begin());
            keys.assign(layers_,{}); values.assign(layers_,{});
            for (std::size_t i=0;i<tokens.size();++i) {
                const auto* emb=tensor("token_embedding.weight");
                std::vector<float> x(width_);
                std::copy_n(emb->data.data()+static_cast<std::size_t>(tokens[i])*width_,width_,x.data());
                if (!step(x,i,keys,values,logits)) return false;
            }
        }
        tokens.push_back(next);
        const auto* emb=tensor("token_embedding.weight");
        std::vector<float> x(width_);
        std::copy_n(emb->data.data()+static_cast<std::size_t>(next)*width_,width_,x.data());
        if (!step(x,tokens.size()-1U,keys,values,logits)) return false;
    }
    return true;
}
}
