#include <bits/stdc++.h>
using namespace std;

static const char* DB_FILENAME = "bpt_storage.dat";
static const uint64_t MAGIC = 0x314244564BULL; // tag

template <class T>
static bool read_bin(ifstream &in, T &val) {
    return static_cast<bool>(in.read(reinterpret_cast<char*>(&val), sizeof(T)));
}

template <class T>
static bool write_bin(ofstream &out, const T &val) {
    return static_cast<bool>(out.write(reinterpret_cast<const char*>(&val), sizeof(T)));
}

static bool load_db(unordered_map<string, vector<int>> &db) {
    ifstream in(DB_FILENAME, ios::binary);
    if (!in.is_open()) return false;
    uint64_t magic = 0;
    if (!read_bin(in, magic)) return false;
    if (magic != MAGIC) return false;
    uint32_t key_count = 0;
    if (!read_bin(in, key_count)) return false;
    db.reserve(key_count * 2 + 1);
    for (uint32_t i = 0; i < key_count; ++i) {
        uint16_t klen = 0;
        if (!read_bin(in, klen)) return false;
        string key;
        key.resize(klen);
        if (!in.read(&key[0], klen)) return false;
        uint32_t vcount = 0;
        if (!read_bin(in, vcount)) return false;
        vector<int> vals;
        vals.resize(vcount);
        if (vcount) {
            if (!in.read(reinterpret_cast<char*>(vals.data()), vcount * sizeof(int))) return false;
        }
        sort(vals.begin(), vals.end());
        vals.erase(unique(vals.begin(), vals.end()), vals.end());
        db.emplace(std::move(key), std::move(vals));
    }
    return true;
}

static bool save_db(const unordered_map<string, vector<int>> &db) {
    const string tmpname = string(DB_FILENAME) + ".tmp";
    ofstream out(tmpname, ios::binary | ios::trunc);
    if (!out.is_open()) return false;
    if (!write_bin(out, MAGIC)) return false;
    uint32_t key_count = static_cast<uint32_t>(db.size());
    if (!write_bin(out, key_count)) return false;

    vector<string> keys;
    keys.reserve(db.size());
    for (auto &p : db) keys.push_back(p.first);
    sort(keys.begin(), keys.end());

    for (const auto &k : keys) {
        auto it = db.find(k);
        if (it == db.end()) continue;
        const vector<int> &vals = it->second;
        uint16_t klen = static_cast<uint16_t>(k.size());
        if (!write_bin(out, klen)) return false;
        if (!out.write(k.data(), klen)) return false;
        uint32_t vcount = static_cast<uint32_t>(vals.size());
        if (!write_bin(out, vcount)) return false;
        if (vcount) {
            if (!out.write(reinterpret_cast<const char*>(vals.data()), vcount * sizeof(int))) return false;
        }
    }
    out.flush();
    out.close();
    std::error_code ec;
    std::filesystem::rename(tmpname, DB_FILENAME, ec);
    if (ec) {
        std::filesystem::remove(DB_FILENAME, ec);
        ec.clear();
        std::filesystem::rename(tmpname, DB_FILENAME, ec);
    }
    return true;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    unordered_map<string, vector<int>> db;
    db.reserve(1 << 16);

    load_db(db);

    int n;
    if (!(cin >> n)) return 0;
    string cmd, key;
    int value;

    for (int i = 0; i < n; ++i) {
        cin >> cmd;
        if (cmd == "insert") {
            cin >> key >> value;
            auto &vec = db[key];
            auto it = lower_bound(vec.begin(), vec.end(), value);
            if (it == vec.end() || *it != value) vec.insert(it, value);
        } else if (cmd == "delete") {
            cin >> key >> value;
            auto itmap = db.find(key);
            if (itmap != db.end()) {
                auto &vec = itmap->second;
                auto it = lower_bound(vec.begin(), vec.end(), value);
                if (it != vec.end() && *it == value) vec.erase(it);
                if (vec.empty()) db.erase(itmap);
            }
        } else if (cmd == "find") {
            cin >> key;
            auto itmap = db.find(key);
            if (itmap == db.end() || itmap->second.empty()) {
                cout << "null\n";
            } else {
                const auto &vec = itmap->second;
                for (size_t j = 0; j < vec.size(); ++j) {
                    if (j) cout << ' ';
                    cout << vec[j];
                }
                cout << '\n';
            }
        } else {
            string line;
            getline(cin, line);
        }
    }

    save_db(db);
    return 0;
}

