#include "HostelEase.h"
#include "DatabaseManager.h"
#include "Utils.h"
#include <iostream>

int main() {
    auto config = loadConfig("config/db_config.ini");
    if (config.empty()) {
        std::cerr << "Unable to open config/db_config.ini. Update the database connection file and rerun.\n";
        return 1;
    }

    try {
        DatabaseManager database(config);
        database.connect();
        database.initializeSchema();

        HostelEase app(database);
        app.run();
    } catch (const std::exception &ex) {
        std::cerr << "Error: " << ex.what() << "\n";
        return 1;
    }

    return 0;
}
