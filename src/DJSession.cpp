
#include "DJSession.h"
#include <iostream>
#include <algorithm>
#include <sstream>
#include <dirent.h>

// ========== CONSTRUCTORS & RULE OF 5 ==========


DJSession::DJSession(const std::string& name, bool play_all)
    : session_name(name),
    library_service(),
    controller_service(),
    mixing_service(),
    config_manager(),
    session_config(),
    track_titles(),
    play_all(play_all),
    stats()
      {
    std::cout << "DJ Session System initialized: " << session_name << std::endl;
}


DJSession::~DJSession() {
    std::cout << "Shutting down DJ Session System: " << session_name << std::endl;
}

// ========== CORE FUNCTIONALITY ==========
bool DJSession::load_playlist(const std::string& playlist_name)  {
    std::cout << "[System] Loading playlist: " << playlist_name << "\n";
    
    // Find the playlist in the session config
    auto it = session_config.playlists.find(playlist_name);
    if (it == session_config.playlists.end()) {
        std::cerr << "[ERROR] Playlist '" << playlist_name << "' not found in configuration.\n";
        return false;
    }
    
    // Load playlist from track indices
    library_service.loadPlaylistFromIndices(playlist_name, it->second);
    
    if (library_service.getPlaylist().is_empty()) {
        return false;
    }
    
    track_titles = library_service.getTrackTitles();
    return true;
}

/**
 * TODO: Implement load_track_to_controller method
 * 
 * REQUIREMENTS:
 * 1. Track Retrieval
 *    - Find track in library using track name
 *    - Handle case when track is not found
 *    - Update error stats if track not found
 * 
 * 2. Controller Loading
 *    - Delegate loading to controller_service
 *    - Pass track by reference to controller
 * 
 * 3. Return Values
 *    1: Cache HIT
 *    0: Cache MISS (or error)
 *   -1: Cache MISS with eviction
 * 
 * @param track_name: Name of track to load
 * @return: Cache operation result code

 */
int DJSession::load_track_to_controller(const std::string& track_name) {
    //save the pointer to the song
    AudioTrack* track = library_service.findTrack(track_name);

    //check not nullptr
    if(track == nullptr){
        std::cerr << "[ERROR] Track: \""
          << track_name
          << "\" not found in library" << std::endl;
        stats.errors ++;
        return 0;
    }

    std::cout << "[System] Loading track '"
          << track_name
          << "' to controller..." << std::endl;

    //save the result of the func
    int result = controller_service.loadTrackToCache(*track);

    //for every outcome...
    if (result == 1){
        stats.cache_hits ++;
    }
    else if (result == 0){
        stats.cache_misses ++;
    }
    else if (result == -1){
        stats.cache_evictions ++;
        stats.cache_misses ++;
    }
    else if (result == -2) 
    {
    stats.cache_misses++;
    stats.errors++;
    }
    
    return result;
}

/**
 * TODO: Implement load_track_to_mixer_deck method
 * 
 * @param track_title: Title of track to load to mixer
 * @return: Whether track was successfully loaded to a deck
 */

bool DJSession::load_track_to_mixer_deck(const std::string& track_title) {

    std::cout << "[System] Delegating track transfer to MixingEngineService for: "
              << track_title << std::endl;

    // Retrieve the track from the controller cache
    AudioTrack* track = controller_service.getTrackFromCache(track_title);

    // Check whether the track was found
    if (track == nullptr) {
        std::cerr << "[ERROR] Track: \""
                  << track_title
                  << "\" not found in cache" << std::endl;

        stats.errors++;
        return false;
    }

    // Send the track to the Mixing Engine
    int t = mixing_service.loadTrackToDeck(*track);

    // Check which deck received the track
    if (t == 0) {
        // Track successfully loaded to Deck A
        stats.deck_loads_a++;
        stats.transitions++;
    }
    else if (t == 1) {
        // Track successfully loaded to Deck B
        stats.deck_loads_b++;
        stats.transitions++;
    }
    else {
        // Handle loading failure or unexpected return value
        std::cerr << "[ERROR] Track: \""
                  << track_title
                  << "\" failed to load to mixer deck" << std::endl;

        stats.errors++;
        return false;
    }

    return true;
}



/**
 * @brief Main simulation loop that orchestrates the DJ performance session.
 * @note Supports both interactive and All Playlists modes.
 * @note Tracks statistics and handles errors throughout the session.
 */
void DJSession::simulate_dj_performance() {

    std::cout << "=== DJ Controller System ===" << std::endl;
    std::cout << "Starting interactive DJ session..." << std::endl;

    // 1. Load configuration
    if (!load_configuration()) {
        std::cerr << "[ERROR] Failed to load configuration. Aborting session."
                  << std::endl;
        return;
    }

    // 2. Build the track library from configuration data
    library_service.buildLibrary(session_config.library_tracks);

    // 3. Check that playlists exist
    if (session_config.playlists.empty()) {
        std::cerr << "[ERROR] No playlists found in configuration. Aborting session."
                  << std::endl;
        return;
    }

    std::cout << "\nStarting DJ performance simulation..." << std::endl;
    std::cout << "BPM Tolerance: " << session_config.bpm_tolerance << " BPM" << std::endl;
    std::cout << "Auto Sync: "
              << (session_config.auto_sync ? "enabled" : "disabled") << std::endl;
    std::cout << "Cache Capacity: "
              << session_config.controller_cache_size
              << " slots (LRU policy)" << std::endl;

    std::cout << "\n--- Processing Tracks ---" << std::endl;

    // 4. Prepare the playlist names for All Playlists mode
    std::vector<std::string> playlist_names;

    if (play_all) {
        // Extract all playlist names from the configuration map
        for (const auto& pair : session_config.playlists) {
            playlist_names.push_back(pair.first);
        }
        // std::map already keeps its keys sorted alphabetically
    }

    // Keep track of the next playlist in All Playlists mode
    size_t playlist_index = 0;

    // 5. Main playlist selection loop
    while (true) {

        std::string playlist_name;

        if (play_all) {

            // Stop when all playlists have been processed
            if (playlist_index >= playlist_names.size()) {
                break;
            }

            // Select the next playlist
            playlist_name = playlist_names[playlist_index];
            playlist_index++;
        }
        else {

            // Ask the user to select a playlist
            playlist_name = display_playlist_menu_from_config();
        }

        // An empty name means the user cancelled the selection
        if (playlist_name.empty()) {
            break;
        }

        // 6. Load the selected playlist
        if (!load_playlist(playlist_name)) {

            std::cerr << "[ERROR] Playlist: \""
                      << playlist_name
                      << "\" failed to load" << std::endl;

            stats.errors++;

            // Print the summary for this failed playlist
            print_session_summary();

            // Reset statistics before the next playlist
            stats.tracks_processed = 0;
            stats.cache_hits = 0;
            stats.cache_misses = 0;
            stats.cache_evictions = 0;
            stats.deck_loads_a = 0;
            stats.deck_loads_b = 0;
            stats.transitions = 0;
            stats.errors = 0;

            // Continue to the next playlist or menu
            continue;
        }

        // 7. Process every track in the selected playlist
        for (size_t i = 0; i < track_titles.size(); ++i) {

            // Count every attempted track, including failed attempts
            stats.tracks_processed++;

            // Get the current track title
            std::string title = track_titles[i];

            // Print the processing message
            std::cout << "\n--- Processing: "
                      << title << " ---" << std::endl;

            // 8. Load the track into the controller cache
            int controller_result = load_track_to_controller(title);

            // If cloning failed, skip this track
            if (controller_result == -2) {
                continue;
            }

            // A return value of 0 can mean either:
            // - Successful Cache MISS
            // - Track not found in the library
            // Check whether the track actually exists before continuing
            if (controller_result == 0 &&
                library_service.findTrack(title) == nullptr) {
                continue;
            }

            // 9. Load the track from the cache into the mixer
            bool mixer_result = load_track_to_mixer_deck(title);

            // If deck loading failed, continue with the next track
            if (!mixer_result) {
                continue;
            }
        }

        // 10. Print statistics for the completed playlist
        print_session_summary();

        // 11. Reset all statistics before processing the next playlist
        stats.tracks_processed = 0;
        stats.cache_hits = 0;
        stats.cache_misses = 0;
        stats.cache_evictions = 0;
        stats.deck_loads_a = 0;
        stats.deck_loads_b = 0;
        stats.transitions = 0;
        stats.errors = 0;
    }

    // 12. Print the final session message
    if (play_all) {
        std::cout << "[System] All playlists played." << std::endl;
    }
    else {
        std::cout << "[System] Session cancelled by user." << std::endl;
    }
}


/* 
 * Helper method to load session configuration from file
 * 
 * @return: true if configuration loaded successfully; false on error
 */
bool DJSession::load_configuration() {
    const std::string config_path = "bin/dj_config.txt";
    
    std::cout << "Loading configuration from: " << config_path << std::endl;
    
    if (!SessionFileParser::parse_config_file(config_path, session_config)) {
        std::cerr << "[ERROR] Failed to parse configuration file: " << config_path << std::endl;
        return false;
    }
    
    std::cout << "Configuration loaded successfully." << std::endl;
    std::cout << "BPM Tolerance: " << session_config.bpm_tolerance << " BPM" << std::endl;
    std::cout << "Auto Sync: " << (session_config.auto_sync ? "enabled" : "disabled") << std::endl;
    std::cout << "Cache Size: " << session_config.controller_cache_size << " slots" << std::endl;
    mixing_service.set_auto_sync(session_config.auto_sync);
    mixing_service.set_bpm_tolerance(session_config.bpm_tolerance);
    //update cache size in LRUCache
    controller_service.set_cache_size(session_config.controller_cache_size);
    return true;
}

std::string DJSession::display_playlist_menu_from_config() {
    if (session_config.playlists.empty()) {
        return "";
    }
    
    std::cout << "\n=== Available Playlists ===" << std::endl;
    
    // Build sorted list of playlist names
    std::vector<std::string> playlist_names;
    for (const auto& pair : session_config.playlists) {
        playlist_names.push_back(pair.first);
    }
    std::sort(playlist_names.begin(), playlist_names.end());
    
    // Display numbered list
    for (size_t i = 0; i < playlist_names.size(); ++i) {
        std::cout << (i + 1) << ". " << playlist_names[i] << std::endl;
    }
    std::cout << "0. Cancel" << std::endl;
    
    // Prompt for user selection with validation
    int selection = -1;
    while (true) {
        std::cout << "\nSelect a playlist (1-" << playlist_names.size() << ", 0 to cancel): ";
        std::string input;
        
        if (!std::getline(std::cin, input)) {
            std::cout << "\n[ERROR] Input error. Cancelling session." << std::endl;
            return "";
        }
        
        std::stringstream ss(input);
        if (ss >> selection && ss.eof()) {
            if (selection == 0) {
                return "";
            } else if (selection >= 1 && selection <= static_cast<int>(playlist_names.size())) {
                std::string selected_name = playlist_names[selection - 1];
                std::cout << "Selected: " << selected_name << std::endl;
                return selected_name;
            }
        }
        
        std::cout << "Invalid selection. Please enter a number between 1 and " 
                  << playlist_names.size() << ", or 0 to cancel." << std::endl;
    }
}

void DJSession::print_session_summary() const {
    std::cout << "\n=== DJ Session Summary ===" << std::endl;
    std::cout << "Session: " << session_name << std::endl;
    std::cout << "Tracks processed: " << stats.tracks_processed << std::endl;
    std::cout << "Cache hits: " << stats.cache_hits << std::endl;
    std::cout << "Cache misses: " << stats.cache_misses << std::endl;
    std::cout << "Cache evictions: " << stats.cache_evictions << std::endl;
    std::cout << "Deck A loads: " << stats.deck_loads_a << std::endl;
    std::cout << "Deck B loads: " << stats.deck_loads_b << std::endl;
    std::cout << "Transitions: " << stats.transitions << std::endl;
    std::cout << "Errors: " << stats.errors << std::endl;
    std::cout << "=== Session Complete ===" << std::endl;
}