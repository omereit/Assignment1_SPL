#include "DJLibraryService.h"
#include "SessionFileParser.h"
#include "MP3Track.h"
#include "WAVTrack.h"
#include <iostream>
#include <memory>
#include <filesystem>


DJLibraryService::DJLibraryService(const Playlist& playlist) 
    : playlist(playlist), library() {}



//Eitan DTOR
DJLibraryService::~DJLibraryService() {

    // Iterate over all the original tracks owned by the library
    for (AudioTrack* track : library) {
        // Delete the dynamically allocated track
        // This also calls the appropriate derived destructor (MP3Track/WAVTrack)
        delete track;
    }

    // Clear the vector after deleting all its tracks
    // This removes the stored pointer values from the vector
    library.clear();
}



/**
 * @brief Load a playlist from track indices referencing the library
 * @param library_tracks Vector of track info from config
 */
void DJLibraryService::buildLibrary(const std::vector<SessionConfig::TrackInfo>& library_tracks) {
   
    //Eitan
   
    // Iterate over all the tracks received from the configuration file
    for (size_t i = 0; i < library_tracks.size(); ++i) {

        // Get a reference to the current track's information
        // Using a reference avoids copying the TrackInfo object
        const SessionConfig::TrackInfo& info = library_tracks[i];

        // Create an empty PointerWrapper that will temporarily own the new track
        PointerWrapper<AudioTrack> track;

        // Check whether the current track is an MP3
        if (info.type == "MP3") {

            // Create an MP3Track using the information from the configuration
            // reset() transfers ownership of the newly created object to the wrapper
            track.reset(new MP3Track(
                info.title,
                info.artists,
                info.duration_seconds,
                info.bpm,
                info.extra_param1,       // MP3 bitrate
                info.extra_param2 != 0   // Convert ID3 tag value to bool
            ));
        }
        // Check whether the current track is a WAV
        else if (info.type == "WAV") {

            // Create a WAVTrack using the information from the configuration
            track.reset(new WAVTrack(
                info.title,
                info.artists,
                info.duration_seconds,
                info.bpm,
                info.extra_param1,  // WAV sample rate
                info.extra_param2   // WAV bit depth
            ));
        }

        // Handle unsupported audio formats
        else {
            std::cerr << "[WARNING] Unsupported track format: "
                      << info.type << std::endl;
            continue;
        }

        // Add the raw pointer to the library vector
        // The PointerWrapper still owns the object at this point
        library.push_back(track.get());

        // Transfer ownership from PointerWrapper to the library vector
        // The wrapper becomes empty and will no longer delete the track
        track.release();
    }

    // Print the total number of successfully loaded tracks
    std::cout << "[INFO] Track library built: "
              << library.size() << " tracks loaded" << std::endl;
}
    

/**
 * @brief Display the current state of the DJ library playlist
 * 
 */
void DJLibraryService::displayLibrary() const {
    std::cout << "=== DJ Library Playlist: " 
              << playlist.get_name() << " ===" << std::endl;

    if (playlist.is_empty()) {
        std::cout << "[INFO] Playlist is empty.\n";
        return;
    }

    // Let Playlist handle printing all track info
    playlist.display();

    std::cout << "Total duration: " << playlist.get_total_duration() << " seconds" << std::endl;
}

/**
 * @brief Get a reference to the current playlist
 * 
 * @return Playlist& 
 */
Playlist& DJLibraryService::getPlaylist() {
    // Your implementation here
    return playlist;
}

/**
 * TODO: Implement findTrack method
 * 
 * HINT: Leverage Playlist's find_track method
 */
AudioTrack* DJLibraryService::findTrack(const std::string& track_title) {
    // Your implementation here
    return nullptr; // Placeholder
}

void DJLibraryService::loadPlaylistFromIndices(const std::string& playlist_name, 
                                               const std::vector<int>& track_indices) {
    // Your implementation here
    // For now, add a placeholder to fix the linker error
    (void)playlist_name;  // Suppress unused parameter warning
    (void)track_indices;  // Suppress unused parameter warning
}
/**
 * TODO: Implement getTrackTitles method
 * @return Vector of track titles in the playlist
 */
std::vector<std::string> DJLibraryService::getTrackTitles() const {
    // Your implementation here
    return std::vector<std::string>(); // Placeholder
}
