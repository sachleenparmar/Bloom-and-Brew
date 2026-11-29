#pragma once

#include <array>
#include <string>
#include <vector>

class CrowDialogue
{
public:
    static constexpr size_t LINES_PER_PAGE = 3;

    void reset()
    {
        cached_text.clear();
        wrapped_lines.clear();
        first_line = 0;
        cached_width = 0.f;
    }

    void update(const std::string &text, float width, const std::array<float, 256> &advances)
    {
        if (text == cached_text && width == cached_width)
            return;

        reset();
        cached_text = text;
        cached_width = width;

        if (text.empty())
            return;

        std::string line;
        float line_width = 0.f;
        auto flush = [&] {
            wrapped_lines.push_back(line);
            line.clear();
            line_width = 0.f;
        };

        for (size_t pos = 0; pos < text.size();){
            if (text[pos] == '\n') {
                flush();
                ++pos;
                continue;
            }

            if (text[pos] == ' ' || text[pos] == '\t' || text[pos] == '\r'){
                ++pos;
                continue;
            }

            const size_t start = pos;
            float word_width = 0.f;

            while (pos < text.size() && text[pos] != ' ' && text[pos] != '\t' &&
                   text[pos] != '\r' && text[pos] != '\n')
                word_width += advances[static_cast<unsigned char>(text[pos++])];

            const float space_width = advances[static_cast<unsigned char>(' ')];

            if (!line.empty() && line_width + space_width + word_width > width)
                flush();

            if (!line.empty()){
                line += ' ';
                line_width += space_width;
            }

            // Split oversized words rather than letting them run beyond the body
            for (size_t i = start; i < pos; ++i){
                const float advance = advances[static_cast<unsigned char>(text[i])];
                if (!line.empty() && line_width + advance > width)
                    flush();
                line += text[i];
                line_width += advance;
            }
        }
        if (!line.empty() || text.back() == '\n')
            flush();
    }

    // True consumes the click locally; false lets the cutscene advance its SAY.
    bool advance()
    {
        if (first_line + LINES_PER_PAGE < wrapped_lines.size()){
            first_line += LINES_PER_PAGE;
            return true;
        }
        first_line = 0; // A following SAY may contain exactly the same text.
        return false;
    }

    const std::vector<std::string> &lines() const { return wrapped_lines; }
    size_t firstLine() const { return first_line; }

private:
    std::string cached_text;
    float cached_width = 0.f;
    std::vector<std::string> wrapped_lines;
    size_t first_line = 0;
};
