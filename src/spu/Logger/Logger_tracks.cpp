#include "fmdt/tracking/tracking_io.h"
#include "fmdt/tools.h"

#include "fmdt/spu/Logger/Logger_tracks.hpp"

Logger_tracks::Logger_tracks(const std::string tracks_path, const size_t fra_start,
                             const tracking_data_t* tracking_data, const bool hexa_float, const bool write_at_end)
: spu::module::Stateful(), tracks_path(tracks_path), fra_start(fra_start), tracking_data(tracking_data),
  hexa_float(hexa_float), write_at_end(write_at_end), last_frame(0), has_last_frame(false) {
    assert(tracking_data != NULL);

    const std::string name = "Logger_tracks";
    this->set_name(name);
    this->set_short_name(name);

    auto &p = this->create_task("write");
    auto ps_in_frame = this->template create_socket_in<uint32_t>(p, "in_frame", 1);

    if (!tracks_path.empty())
        tools_create_folder(tracks_path.c_str());

    this->create_codelet(p, [ps_in_frame]
                         (spu::module::Module &m, spu::runtime::Task &t, const size_t frame_id) -> int {
        auto &lgr_trk = static_cast<Logger_tracks&>(m);

        const uint32_t in_frame = *t[ps_in_frame].get_dataptr<const uint32_t>();

        if (in_frame > (uint32_t)lgr_trk.fra_start && !lgr_trk.tracks_path.empty()) {
            if (lgr_trk.write_at_end) {
                lgr_trk.last_frame = in_frame;
                lgr_trk.has_last_frame = true;
            } else
                lgr_trk.write(in_frame);
        }

        return spu::runtime::status_t::SUCCESS;
    });
}

void Logger_tracks::write(const uint32_t frame) const {
    char file_path[256];
    if (this->hexa_float)
        snprintf(file_path, sizeof(file_path), "%s/%05u_hexa.txt", this->tracks_path.c_str(), frame);
    else
        snprintf(file_path, sizeof(file_path), "%s/%05u.txt", this->tracks_path.c_str(), frame);
    FILE* file = fopen(file_path, "a");
    if (file == NULL) {
        fprintf(stderr, "(EE) error while opening '%s'\n", file_path);
        exit(1);
    }
    fprintf(file, "#\n");
    tracking_tracks_write_full(file, this->tracking_data->tracks, this->hexa_float);
    fclose(file);
}

void Logger_tracks::write_last() {
    if (this->write_at_end && this->has_last_frame && !this->tracks_path.empty())
        this->write(this->last_frame);
}

Logger_tracks::~Logger_tracks() {}
