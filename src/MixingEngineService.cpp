#include "MixingEngineService.h"
#include <iostream>
#include <memory>
#include <cstdlib>

/**
 * TODO: Implement MixingEngineService constructor
 */
MixingEngineService::MixingEngineService()
    : decks{nullptr,nullptr}, active_deck(0), auto_sync(false), bpm_tolerance(0)
{
    // Eitan - Both decks begin empty
    std::cout << "[MixingEngineService] Initialized with 2 empty decks."
              << std::endl;
}

/**
 * TODO: Implement MixingEngineService destructor
 */
MixingEngineService::~MixingEngineService() {
    //Eitan - DTOR
    
    // Log the cleanup process
    std::cout << "[MixingEngineService] Cleaning up decks..."
              << std::endl;

    // Delete all tracks currently owned by the Mixer
    for (size_t i = 0; i < 2; ++i) {
        delete decks[i];

        // Mark the deck as empty
        decks[i] = nullptr;
    }
}


/**
 * TODO: Implement loadTrackToDeck method
 * @param track: Reference to the track to be loaded
 * @return: Index of the deck where track was loaded, or -1 on failure
 */
int MixingEngineService::loadTrackToDeck(const AudioTrack& track) {
    //Eitan loadTrackToDeck

    std::cout << "\n=== Loading Track to Deck ===" << std::endl;

    // Step 1: Create a polymorphic clone
    PointerWrapper<AudioTrack> cloned_track = track.clone();

    // Step 2: Check if cloning failed
    if (!cloned_track) {
        std::cerr << "[ERROR] Track: \""
                  << track.get_title()
                  << "\" failed to clone" << std::endl;
        return -1;
    }

    //choose the target deck
    // Check whether a track was already active
    bool had_active_track = (decks[active_deck] != nullptr);

    // Remember which deck was previously active
    size_t previous_active_deck = active_deck;

    size_t target;

    if (!had_active_track) {
        target = 0;
    }
    else {
        target = 1 - active_deck;
    }

    std::cout << "[Deck Switch] Target deck: "
          << target << std::endl;

    //unloading a deck
    if (decks[target] != nullptr) {
        // Delete the track owned by the target deck
        delete decks[target];

        // Mark the deck as empty
        decks[target] = nullptr;
    }

    // Prepare the new track
    cloned_track->load();
    cloned_track->analyze_beatgrid();
    

    // BPM synchronization
    if(had_active_track && auto_sync && !can_mix_tracks(cloned_track)){
        sync_bpm(cloned_track);
    }


    // Transfer ownership of the new track
    decks[target] = cloned_track.release();

    std::cout << "[Load Complete] '"
          << decks[target]->get_title()
          << "' is now loaded on deck "
          << target << std::endl;

    // Unload the previous active deck only if it contained a track
    if (had_active_track) {

        std::cout << "[Unload] Unloading previous deck "
          << previous_active_deck << " ("
          << decks[previous_active_deck]->get_title()
          << ")" << std::endl;

        delete decks[previous_active_deck];
        decks[previous_active_deck] = nullptr;
    }

    // Update the active deck
    active_deck = target;
    std::cout << "[Active Deck] Switched to deck "
          << target << std::endl;

    return static_cast<int>(target); 
}

/**
 * @brief Display current deck status
 */
void MixingEngineService::displayDeckStatus() const {
    std::cout << "\n=== Deck Status ===\n";
    for (size_t i = 0; i < 2; ++i) {
        if (decks[i])
            std::cout << "Deck " << i << ": " << decks[i]->get_title() << "\n";
        else
            std::cout << "Deck " << i << ": [EMPTY]\n";
    }
    std::cout << "Active Deck: " << active_deck << "\n";
    std::cout << "===================\n";
}

/**
 * TODO: Implement can_mix_tracks method
 * 
 * Check if two tracks can be mixed based on BPM difference.
 * 
 * @param track: Track to check for mixing compatibility
 * @return: true if BPM difference <= tolerance, false otherwise
 */ // EYAL - can mix tracks
bool MixingEngineService::can_mix_tracks(const PointerWrapper<AudioTrack>& track) const {
    // check both not nullptr
    if (decks[active_deck] != nullptr && track){
        //get both bpm
        int a = track->get_bpm();
        int b = decks[active_deck]->get_bpm();
        //caculate the diffrence
        int tot = std::abs(a-b);
        return (tot <= bpm_tolerance);
    // if anything doesnt fit - return false
    }
    return false; 
}

/**
 * TODO: Implement sync_bpm method
 * @param track: Track to synchronize with active deck
 */ //EYAL- sync bpm
void MixingEngineService::sync_bpm(const PointerWrapper<AudioTrack>& track) const {
    if (decks[active_deck] == nullptr || !track){
        return;
    }
    int original_bpm = track->get_bpm();
    int active_bpm = decks[active_deck]->get_bpm();
    int new_bpm = (original_bpm+active_bpm) / 2 ; //????int
    track->set_bpm(new_bpm);
    std::cout << "[Sync BPM] Syncing BPM from "
          << original_bpm << " to "
          << new_bpm << std::endl;
}
