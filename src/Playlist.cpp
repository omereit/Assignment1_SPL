#include "Playlist.h"
#include "AudioTrack.h"
#include <iostream>
#include <algorithm>
#include <utility>
#include "PointerWrapper.h"
#include <stdexcept>

Playlist::Playlist(const std::string& name) 
    : head(nullptr), playlist_name(name), track_count(0) {
    std::cout << "Created playlist: " << name << std::endl;
}
// TODO: Fix memory leaks!
// Students must fix this in Phase 1
Playlist::~Playlist() {
    #ifdef DEBUG
    std::cout << "Destroying playlist: " << playlist_name << std::endl;
    #endif

    //EITAN - DTOR
    PlaylistNode* current = head;
    while(current){
        PlaylistNode* next = current->next;

        delete current->track;
        delete current;

        current = next;
    }

    head = nullptr;
    track_count = 0;
    //Eitan - end
}

void Playlist::add_track(AudioTrack* track) {
    if (!track) {
        std::cerr << "[ERROR] Cannot add null track to playlist" << std::endl;
        return;
    }

    // Create new node - this allocates memory!
    PlaylistNode* new_node = new PlaylistNode(track);

    // Add to front of list
    new_node->next = head;
    head = new_node;
    track_count++;

    std::cout << "Added '" << track->get_title() << "' to playlist '" 
              << playlist_name << "'" << std::endl;
}

void Playlist::remove_track(const std::string& title) {
    PlaylistNode* current = head;
    PlaylistNode* prev = nullptr;

    // Find the track to remove
    while (current && current->track->get_title() != title) {
        prev = current;
        current = current->next;
    }

    if (current) {
        // Remove from linked list
        if (prev) {
            prev->next = current->next;
        } else {
            head = current->next;
        }

        //Eitan - remove from heap
        delete current->track;
        delete current;
        //end

        track_count--;
        std::cout << "Removed '" << title << "' from playlist" << std::endl;

    } else {
        std::cout << "Track '" << title << "' not found in playlist" << std::endl;
    }
}

void Playlist::display() const {
    std::cout << "\n=== Playlist: " << playlist_name << " ===" << std::endl;
    std::cout << "Track count: " << track_count << std::endl;

    PlaylistNode* current = head;
    int index = 1;

    while (current) {
        std::vector<std::string> artists = current->track->get_artists();
        std::string artist_list;

        std::for_each(artists.begin(), artists.end(), [&](const std::string& artist) {
            if (!artist_list.empty()) {
                artist_list += ", ";
            }
            artist_list += artist;
        });

        AudioTrack* track = current->track;
        std::cout << index << ". " << track->get_title() 
                  << " by " << artist_list
                  << " (" << track->get_duration() << "s, " 
                  << track->get_bpm() << " BPM)" << std::endl;
        current = current->next;
        index++;
    }

    if (track_count == 0) {
        std::cout << "(Empty playlist)" << std::endl;
    }
    std::cout << "========================\n" << std::endl;
}

AudioTrack* Playlist::find_track(const std::string& title) const {
    PlaylistNode* current = head;

    while (current) {
        if (current->track->get_title() == title) {
            return current->track;
        }
        current = current->next;
    }

    return nullptr;
}

int Playlist::get_total_duration() const {
    int total = 0;
    PlaylistNode* current = head;

    while (current) {
        total += current->track->get_duration();
        current = current->next;
    }

    return total;
}

std::vector<AudioTrack*> Playlist::getTracks() const {
    std::vector<AudioTrack*> tracks;
    PlaylistNode* current = head;
    while (current) {
        if (current->track)
            tracks.push_back(current->track);
        current = current->next;
    }
    return tracks;
}


//Move assignment operator for loadPlaylistFromIndices function (phase 4)
Playlist& Playlist::operator=(Playlist&& other) noexcept {

    // 1. Handle self-assignment
    // Prevent deleting our own resources if both objects are identical
    if (this == &other) {
        return *this;
    }

    // 2. Delete all existing nodes and tracks owned by this Playlist
    PlaylistNode* current = head;

    while (current != nullptr) {

        // Save the next node before deleting the current one
        PlaylistNode* next = current->next;

        // Delete the AudioTrack owned by this node
        delete current->track;

        // Delete the current linked-list node
        delete current;

        // Move to the next node
        current = next;
    }

    // 3. Transfer ownership of the linked list from other
    head = other.head;

    // 4. Move the playlist name
    playlist_name = std::move(other.playlist_name);

    // 5. Transfer the number of tracks
    track_count = other.track_count;

    // 6. Reset the source Playlist
    // It must no longer point to resources that we now own
    other.head = nullptr;
    other.track_count = 0;
    other.playlist_name.clear();

    // Return the current Playlist to support chained assignments
    return *this;
}



//Eitan Copy Constructor - DEEPCOPY
Playlist::Playlist(const Playlist& other)
    : head(nullptr),
      playlist_name(other.playlist_name),
      track_count(0)
{
    // Keep track of the last node so we can preserve the original order
    PlaylistNode* tail = nullptr;

    try {
        // Iterate over all nodes in the original Playlist
        PlaylistNode* current = other.head;

        while (current != nullptr) {

            // Create an independent clone of the current track
            PointerWrapper<AudioTrack> cloned_track =
                current->track->clone();

            // Make sure cloning succeeded
            if (!cloned_track) {
                throw std::runtime_error(
                    "Failed to clone track while copying Playlist");
            }

            // Create a new node containing the cloned track
            // The PointerWrapper still owns the track at this point
            PlaylistNode* new_node =
                new PlaylistNode(cloned_track.get());

            // Transfer ownership of the cloned track to the new node
            cloned_track.release();

            // Add the new node to the end of the copied linked list
            // This preserves the original Playlist order
            if (head == nullptr) {
                head = new_node;
            }
            else {
                tail->next = new_node;
            }

            // Update tail to point to the newly created node
            tail = new_node;

            // Update the number of tracks in the copied Playlist
            ++track_count;

            // Move to the next node in the original Playlist
            current = current->next;
        }
    }
    catch (...) {

        // If copying fails, clean up all nodes already created
        PlaylistNode* current = head;

        while (current != nullptr) {

            // Save the next node before deleting the current one
            PlaylistNode* next = current->next;

            // Delete the cloned track owned by this node
            delete current->track;

            // Delete the node itself
            delete current;

            current = next;
        }

        // Reset the partially constructed Playlist
        head = nullptr;
        track_count = 0;

        // Propagate the original exception
        throw;
    }
}
