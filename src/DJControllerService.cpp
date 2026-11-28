#include "DJControllerService.h"
#include "MP3Track.h"
#include "WAVTrack.h"
#include <iostream>
#include <memory>
#include <utility>

DJControllerService::DJControllerService(size_t cache_size)
    : cache(cache_size) {}
/**
 * TODO: Implement loadTrackToCache method
 */
int DJControllerService::loadTrackToCache(AudioTrack& track) {
    // Eitan: LOAD TRACK TO CACHE

    // 1. Check for cache HIT
    if (cache.contains(track.get_title())) {
        cache.get(track.get_title());
        return 1;
    }

    // 2. Create a polymorphic clone
    PointerWrapper<AudioTrack> cloned_track = track.clone();

    // 3. Check if cloning succeeded
    if (!cloned_track) {
        std::cerr << "[ERROR] Track: \"" << track.get_title()
                  << "\" failed to clone" << std::endl;
        return -2;
    }

    // 4. Prepare the cloned track
    cloned_track->load();
    cloned_track->analyze_beatgrid();

    // 5. Insert into cache and transfer ownership
    bool evicted = cache.put(std::move(cloned_track));

    // 6. Return the appropriate result
    if (evicted) {
        return -1;
    }

    return 0;

    // end
}

void DJControllerService::set_cache_size(size_t new_size) {
    cache.set_capacity(new_size);
}
//implemented
void DJControllerService::displayCacheStatus() const {
    std::cout << "\n=== Cache Status ===\n";
    cache.displayStatus();
    std::cout << "====================\n";
}

/**
 * TODO: Implement getTrackFromCache method
 */
AudioTrack* DJControllerService::getTrackFromCache(const std::string& track_title) {
    //Eitan
    return cache.get(track_title); 
}
