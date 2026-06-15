#include <curl/curl.h>
#include <iostream>
#include <string>
#include <vector>

struct Cell                         // a struct to carry the coordinate and 
{                                   // character information
    int x;
    std::string ch;
    int y;
};

size_t write_callback(void* contents, size_t size, size_t nmemb, void* userp)
{
    static_cast<std::string*>(userp)->append(
        static_cast<char*>(contents), size * nmemb
    );
    return size * nmemb;            // curl needs this to properly parse
}                                   // its data chunks

std::string fetch(const std::string& url)   // containing this in a small 
{                                           // function for readability
    CURL* curl = curl_easy_init();
    if (!curl)
        throw std::runtime_error("curl init failed");

    std::string html;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &html);

    CURLcode result = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (result != CURLE_OK)
        throw std::runtime_error("download failed");

    return html;                // curl fetches the data from the url for us
}                               // and returns it as a std::string

std::vector<std::string> extract_span_text(const std::string& html)
{                                           // this function extracts usable
    std::vector<std::string> items;         // data from the html format

    size_t table_pos = html.find("<table");     // we find the table tags
    if (table_pos == std::string::npos)
        return items;

    size_t pos = table_pos;

    while (true)
    {
        size_t span_start = html.find("<span", pos); // we find the position
        if (span_start == std::string::npos)         // of the opening - 
            break;

        size_t gt = html.find('>', span_start); 
        if (gt == std::string::npos)
            break;

        size_t span_end = html.find("</span>", gt); // and closing span tags
        if (span_end == std::string::npos)
            break;
                                        // and extract what is inbetween them
        items.push_back(html.substr(gt + 1, span_end - gt - 1));
        pos = span_end + 7;
    }                               
    
    return items;
}

std::vector<Cell> parse_cells(const std::vector<std::string>& items)
{
    std::vector<Cell> cells;

    if (items.size() < 3)
        return cells;

    for (size_t i = 3; i + 2 < items.size(); i += 3)
    {
        Cell cell;
        cell.x = std::stoi(items[i]);
        cell.ch = items[i + 1];
        cell.y = std::stoi(items[i + 2]);
        cells.push_back(cell);
    }

    return cells;                       // we mold the data into Cell structs
}                                       // so we can print them properly

void message(const std::string& url) 
{
    std::string html = fetch(url);
    std::vector<std::string> items = extract_span_text(html);
    std::vector<Cell> cells = parse_cells(items);
    
    if (cells.empty())
        throw std::runtime_error("No cells found");

    int max_x = 0;
    int max_y = 0;

    for (const auto& cell : cells)              // finding max grid size
    {
        max_x = std::max(max_x, cell.x);
        max_y = std::max(max_y, cell.y);
    }

    std::vector<std::vector<std::string>> grid(     // build grid
        max_y + 1, std::vector<std::string>(max_x + 1, " ")
    );

    for (const auto& cell : cells)                  // fill grid with chars
        grid[max_y - cell.y][cell.x] = cell.ch;

    for (const auto& row : grid)                    // show message
    {
        for (const auto& ch : row)
            std::cout << ch;
        std::cout << '\n';
    }
}                                   // grid size, production, and assignment
                                    // can be refactored too, and further
                                    // simplifications of this program are
                                    // certainly possible, but this should
                                    // suffice.
int main()
{
    message("https://docs.google.com/document/d/e/2PACX-1vSvM5gDlNvt7npYHhp_XfsJvuntUhq184By5xO_pA4b_gCWeXb6dM6ZxwN8rE6S4ghUsCj2VKR21oEP/pub");
}
