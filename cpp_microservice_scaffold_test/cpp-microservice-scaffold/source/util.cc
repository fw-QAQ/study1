#include "util.h"
#include "log.h"

#include <fstream>
#include <random>
#include <stdexcept>

namespace biteutil {

void STR::split(const std::string &str, const std::string &sep,
                std::vector<std::string> &result) {

  if (str.empty() || sep.empty()) {
    return;
  }

  result.clear();

  auto pos = 0;
  auto end = str.find(sep, pos);
  while (end != std::string::npos) {
    if (end > pos) {
      result.push_back(str.substr(pos, end - pos));
    }
    pos = end + sep.size();
    end = str.find(sep, pos);
  }

  if (pos < str.size()) {
    result.push_back(str.substr(pos));
  }
}
std::string Random::code() {

  std::random_device rd;
  std::seed_seq seed{rd(), rd(), rd(), rd()};
  std::mt19937_64 engine(seed);

  std::uniform_int_distribution<int> dist(0, 15);

  const std::string chars = "0123456789abcdef";

  
  std::string ret ="";
  for(int i = 0;i < 32;i++)
  {
    int index = dist(engine);
    char c = chars[index];
    ret.push_back(c);
  }

  return ret;
}
bool FUTIL::read(const std::string &filename, std::string &body) {
    std::ifstream ifs;
    ifs.open(filename, std::ios::in | std::ios::binary);
    if (ifs.is_open() == false) {
        ERR("打开文件失败: {}", filename);
        return false;
    }
    ifs.seekg(0, std::ios::end);
    size_t flen = ifs.tellg();
    ifs.seekg(0, std::ios::beg);
    body.resize(flen);
    ifs.read(&body[0], flen);
    if (ifs.good() == false) {
        ERR("读取文件数据失败: {}", filename);
        ifs.close();
        return false;
    }
    ifs.close();
    return true;
}
bool FUTIL::write(const std::string &filename, const std::string &body) {
    std::ofstream ofs;
    ofs.open(filename, std::ios::out | std::ios::binary | std::ios::trunc);
    if (ofs.is_open() == false) {
        ERR("打开文件失败: {}", filename);
        return false;
    }
    ofs.write(body.c_str(), body.size());
    if (ofs.good() == false) {
        ERR("写入文件数据失败: {}", filename);
        ofs.close();
        return false;
    }
    ofs.close();
    return true;
}



std::string Random::code(std::size_t length) {
    if (length == 0) {
        throw std::invalid_argument("numeric code length must be positive");
    }
    // 每次调用使用独立的引擎状态，随机设备提供多份种子，支持多个 RPC 工作线程并发生成。
    std::random_device source;
    std::seed_seq seed{source(), source(), source(), source()};
    std::mt19937_64 engine(seed);
    // 分布的上下界都包含在结果中；直接均匀抽取数字，避免随机数取模带来的分布偏差。
    std::uniform_int_distribution<int> distribution(0, 9);
    std::string result(length, '0');
    for (auto& digit : result) {
        digit = static_cast<char>('0' + distribution(engine));
    }
    return result;
}

} // namespace biteutil