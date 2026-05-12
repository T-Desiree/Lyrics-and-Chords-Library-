#include <iostream>
#include <fstream>
#include <vector>
#include <unordered_map>
#include <map>
#include <set>
#include <stack>
#include <sstream>
#include <algorithm>
#include <iomanip>
using namespace std;


namespace Input {
    string line(const string& prompt, bool required = false) {
        string s;
        while (true) {
            cout << prompt;
            getline(cin, s);
            if (!s.empty() && s.back() == '\r') s.pop_back();
            if (!required || !s.empty()) return s;
            cout << "  Input cannot be empty.\n";
        }
    }

    int integer(const string& prompt) {
        while (true) {
            string raw = line(prompt);
            try {
                size_t pos;
                int v = stoi(raw, &pos);
                if (pos == raw.size()) return v;
            } catch (...) {}
            cout << "  Please enter a valid integer.\n";
        }
    }

}

namespace Music {

    const vector<string> SCALE = {
        "C","C#","D","D#","E","F",
        "F#","G","G#","A","A#","B"
    };

    const map<string,int> CHORD_INDEX = {
        {"C",0},{"C#",1},{"Db",1},
        {"D",2},{"D#",3},{"Eb",3},
        {"E",4},{"F",5},
        {"F#",6},{"Gb",6},
        {"G",7},{"G#",8},{"Ab",8},
        {"A",9},{"A#",10},{"Bb",10},
        {"B",11}
    };

    const unordered_map<string,string> FLAT_TO_SHARP = {
        {"Db","C#"},{"Eb","D#"},{"Gb","F#"},
        {"Ab","G#"},{"Bb","A#"}
    };

    const set<string> VALID_SUFFIXES = {
        "",
        "m","maj","M",
        "5","6","7","9","11","13",
        "m6","m7","m9","m11","m13",
        "maj7","maj9","maj11","maj13",
        "M7",
        "add9","add11",
        "sus2","sus4",
        "dim","dim7",
        "aug",
        "m7b5",
        "7sus2","7sus4",
        "2","4"
    };

    bool splitChord(const string& word, string& root, string& suffix) {
        if (word.size() >= 2) {
            string two = word.substr(0, 2);
            if (CHORD_INDEX.count(two)) {
                root   = two;
                suffix = word.substr(2);
                return true;
            }
        }
        if (!word.empty()) {
            string one = word.substr(0, 1);
            if (CHORD_INDEX.count(one)) {
                root   = one;
                suffix = word.substr(1);
                return true;
            }
        }
        return false;
    }

    bool isChord(const string& word) {
        string root, suffix;
        if (!splitChord(word, root, suffix)) return false;
        return VALID_SUFFIXES.count(suffix) > 0;
    }

    string transposeChord(const string& chord, int steps) {
        string root, suffix;
        if (!splitChord(chord, root, suffix)) return chord;

        auto it = FLAT_TO_SHARP.find(root);
        if (it != FLAT_TO_SHARP.end()) root = it->second;

        int idx    = CHORD_INDEX.at(root);
        int newIdx = ((idx + steps) % 12 + 12) % 12;
        return SCALE[newIdx] + suffix;
    }

    string transposeLine(const string& line, int steps) {
        stringstream ss(line);
        string word, result;
        bool first = true;
        while (ss >> word) {
            if (!first) result += " ";
            result += isChord(word) ? transposeChord(word, steps) : word;
            first = false;
        }
        return result;
    }

    string transposeLyrics(const string& lyrics, int steps) {
        stringstream ss(lyrics);
        string line, result;
        while (getline(ss, line)) {
            result += transposeLine(line, steps) + "\n";
        }
        return result;
    }

}

class Song {
public:
    string title;
    string key;
    string category;
    string lyrics;

    Song() = default;
    Song(string t, string k, string c, string l)
        : title(move(t)), key(move(k)), category(move(c)), lyrics(move(l)) {}

    void transpose(int steps) {
        lyrics = Music::transposeLyrics(lyrics, steps);
        key    = Music::transposeChord(key, steps);
    }

    set<string> chords() const {
        set<string> found;
        stringstream ss(lyrics);
        string w;
        while (ss >> w)
            if (Music::isChord(w)) found.insert(w);
        return found;
    }

    void display() const {
        cout << "\n";
        cout << "  Title    : " << title    << "\n";
        cout << "  Key      : " << key      << "\n";
        cout << "  Category : " << category << "\n";
        cout << "\n" << lyrics << "\n";

        auto ch = chords();
        if (!ch.empty()) {
            cout << "  Chords: ";
            for (const auto& c : ch) cout << c << " ";
            cout << "\n";
        }
    }
};

struct SongSnapshot {
    string title;
    string key;
    string lyrics;
};

class SongBook {
    static constexpr const char* FILE_NAME = "songs.txt";
    static constexpr const char* SEP       = "|||";

    vector<Song>              songs_;
    unordered_map<string,int> index_;
    stack<SongSnapshot>       undoStack_;

    void rebuildIndex() {
        index_.clear();
        for (int i = 0; i < (int)songs_.size(); ++i)
            index_[songs_[i].title] = i;
    }

public:
    SongBook() { load(); }

    void save() const {
        ofstream file(FILE_NAME);
        for (const auto& s : songs_) {
            string lyr = s.lyrics;
            replace(lyr.begin(), lyr.end(), '\n', '~');
            file << s.title << SEP << s.key << SEP
                 << s.category << SEP << lyr << "\n";
        }
    }

    void load() {
        ifstream file(FILE_NAME);
        if (!file.is_open()) return;

        string line;
        while (getline(file, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            vector<string> parts;
            size_t pos;
            while ((pos = line.find(SEP)) != string::npos) {
                parts.push_back(line.substr(0, pos));
                line.erase(0, pos + 3);
            }
            parts.push_back(line);
            if (parts.size() < 4) continue;

            Song s;
            s.title    = parts[0];
            s.key      = parts[1];
            s.category = parts[2];
            s.lyrics   = parts[3];
            replace(s.lyrics.begin(), s.lyrics.end(), '~', '\n');
            songs_.push_back(s);
            index_[s.title] = (int)songs_.size() - 1;
        }
    }

    bool add(const Song& s) {
        if (index_.count(s.title)) return false;
        songs_.push_back(s);
        index_[s.title] = (int)songs_.size() - 1;
        save();
        return true;
    }

    bool remove(const string& title) {
        if (!index_.count(title)) return false;
        songs_.erase(songs_.begin() + index_[title]);
        rebuildIndex();
        save();
        return true;
    }

    Song* find(const string& title) {
        auto it = index_.find(title);
        return (it != index_.end()) ? &songs_[it->second] : nullptr;
    }

    bool transpose(const string& title, int steps) {
        Song* s = find(title);
        if (!s) return false;
        undoStack_.push({ s->title, s->key, s->lyrics });
        s->transpose(steps);
        save();
        return true;
    }

    bool undo() {
        if (undoStack_.empty()) return false;
        SongSnapshot snap = undoStack_.top();
        undoStack_.pop();
        Song* s = find(snap.title);
        if (!s) return false;
        s->key    = snap.key;
        s->lyrics = snap.lyrics;
        save();
        return true;
    }

    bool hasUndo()      const { return !undoStack_.empty(); }
    int  count()        const { return (int)songs_.size(); }
    Song& get(int i)          { return songs_[i]; }
    const Song& get(int i) const { return songs_[i]; }
};


// ─────────────────────────────────────────────
//  UI
// ─────────────────────────────────────────────
class UI {
    SongBook book_;

    static void header(const string& text) {
        cout << "\n=== " << text << " ===\n";
    }

    static void pause() {
        cout << "\nPress Enter to continue...";
        string dummy;
        getline(cin, dummy);
    }

    void listSongs() const {
        if (book_.count() == 0) { cout << "  No songs yet.\n"; return; }
        for (int i = 0; i < book_.count(); ++i) {
            const Song& s = book_.get(i);
            cout << setw(3) << (i + 1) << ". "
                 << s.title
                 << "  [" << s.category << "]"
                 << "  Key: " << s.key << "\n";
        }
    }

    void doAdd() {
        header("Add Song");

        string title = Input::line("  Title    : ", true);

        Song s;
        s.title    = title;
        s.key      = Input::line("  Key      : ");
        s.category = Input::line("  Category : ");

        cout << "  Lyrics (type END on its own line to finish):\n";
        string line;
        while (getline(cin, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line == "END") break;
            s.lyrics += line + "\n";
        }

        if (book_.add(s)) cout << "\n  Song added!\n";
        else              cout << "\n  A song with that title already exists.\n";
        pause();
    }

    void doSearch() {
        header("Search");
        string t = Input::line("  Title: ", true);
        Song* s  = book_.find(t);
        if (s) s->display();
        else   cout << "  Not found.\n";
        pause();
    }

    void doViewAll() {
        header("All Songs");
        listSongs();
        pause();
    }

    void doViewOne() {
        header("View Song");
        if (book_.count() == 0) { cout << "  No songs yet.\n"; pause(); return; }
        listSongs();
        int c = Input::integer("\n  Choose number: ");
        if (c >= 1 && c <= book_.count()) book_.get(c - 1).display();
        else cout << "  Invalid choice.\n";
        pause();
    }

    void doTranspose() {
        header("Transpose");
        string t = Input::line("  Title: ", true);
        if (!book_.find(t)) { cout << "  Not found.\n"; pause(); return; }
        int steps = Input::integer("  Semitone steps (+/-): ");
        book_.transpose(t, steps);
        cout << "  Transposed successfully.\n";
        pause();
    }

    void doUndo() {
        header("Undo Transpose");
        if (!book_.hasUndo())    cout << "  Nothing to undo.\n";
        else if (book_.undo())   cout << "  Last transpose reverted.\n";
        else                     cout << "  Undo failed (song may have been deleted).\n";
        pause();
    }

    void doDelete() {
        header("Delete Song");
        string t = Input::line("  Title: ", true);
        if (book_.remove(t)) cout << "  Deleted.\n";
        else                 cout << "  Not found.\n";
        pause();
    }

public:
    void run() {
        while (true) {
            cout << "\nLyrics & Chords App\n";
            cout << "1. Add Song\n";
            cout << "2. Search Song\n";
            cout << "3. View All Songs\n";
            cout << "4. View One Song\n";
            cout << "5. Transpose\n";
            cout << "6. Undo Transpose\n";
            cout << "7. Delete Song\n";
            cout << "8. Exit\n";

            int choice = Input::integer("  Choice: ");

            switch (choice) {
                case 1: doAdd();       break;
                case 2: doSearch();    break;
                case 3: doViewAll();   break;
                case 4: doViewOne();   break;
                case 5: doTranspose(); break;
                case 6: doUndo();      break;
                case 7: doDelete();    break;
                case 8: cout << "  Goodbye!\n"; return;
                default: cout << "  Invalid choice. Enter 1–8.\n";
            }
        }
    }
};

int main() {
    UI ui;
    ui.run();
    return 0;
}