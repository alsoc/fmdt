#include <stdio.h>
#include <assert.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <algorithm>
#include <memory>
#include <nrc2.h>
#include <vec.h>
#include <streampu.hpp>

#include "fmdt/args.h"
#include "fmdt/tools.h"
#include "fmdt/tools.hpp"
#include "fmdt/macros.h"
#include "fmdt/tracking/tracking_global.h"
#include "fmdt/tracking/tracking_io.h"
#include "fmdt/version.h"

#include "fmdt/spu/CCL/CCL_threshold_features.hpp"
#include "fmdt/spu/Features/Features_merger_CCL_HI_v3.hpp"
#include "fmdt/spu/Motion/Motion.hpp"
#include "fmdt/spu/Features/Features_magnitude.hpp"
#include "fmdt/spu/Features/Features_ellipse.hpp"
#include "fmdt/spu/Features/Features_labels_zero_init.hpp"
#include "fmdt/spu/kNN_matcher/kNN_matcher.hpp"
#include "fmdt/spu/Tracking/Tracking.hpp"
#include "fmdt/spu/Video/Video.hpp"
#include "fmdt/spu/Logger/Logger_RoIs.hpp"
#include "fmdt/spu/Logger/Logger_kNN.hpp"
#include "fmdt/spu/Logger/Logger_motion.hpp"
#include "fmdt/spu/Logger/Logger_tracks.hpp"
#include "fmdt/spu/Logger/Logger_frame.hpp"
#include "fmdt/spu/Framebuffer/Framebuffer.hpp"
#include "fmdt/spu/Image_compute/Image_compute.hpp"

int main(int argc, char** argv) {
    // default values
    char* def_p_vid_in_path = NULL;
    int def_p_vid_in_start = 0;
    int def_p_vid_in_stop = 0;
    int def_p_vid_in_skip = 0;
    int def_p_vid_in_loop = 1;
    int def_p_vid_in_threads = 0;
    char def_p_vid_in_dec[16] = "FFMPEG-IO";
    char def_p_vid_in_dec_hw[16] = "NONE";
    char* def_p_vid_in_opt = NULL;
    char def_p_ccl_impl[16] = "LSLH";
    int def_p_ccl_hyst_lo = 55;
    int def_p_ccl_hyst_hi = 80;
    char* def_p_ccl_fra_path = NULL;
    int def_p_mrp_s_min = 3;
    int def_p_mrp_s_max = 1000;
    int def_p_knn_k = 3;
    int def_p_knn_d = 10;
    float def_p_knn_s = 0.125f;
    int def_p_trk_ext_d = 5;
    int def_p_trk_ext_o = 3;
    float def_p_trk_angle = 20;
    int def_p_trk_star_min = 15;
    int def_p_trk_meteor_min = 3;
    int def_p_trk_meteor_max = 100;
    float def_p_trk_ddev = 4.f;
    float def_p_trk_ell_min = 0.f;
    char* def_p_trk_bb_path = NULL;
    char* def_p_log_path = NULL;
    char* def_p_trk_roi_path = NULL;
    char* def_p_out_probes = NULL;
#ifdef FMDT_ENABLE_PIPELINE
    char def_p_pip_threads[50] = {"[1,4,1]"};
    char def_p_pip_sync[50] = {"[1,1]"};
    char def_p_pip_wait[50] = {"[0,0]"};
    char def_p_pip_pin[50] = {"[0,0,0]"};
    char def_p_pip_pin_vals[50] = {"[[0],[0],[0]]"};
#endif
    int def_p_cca_roi_max1 = 65535; // Maximum number of RoIs before `features_merge_CCL_HI` selection.
    int def_p_cca_roi_max2 = 400; // Maximum number of RoIs after `features_merge_CCL_HI` selection.
    char* def_p_vid_out_path = NULL;
    char* def_p_vid_out_codec = NULL;
    char* def_p_vid_out_opt = NULL;
    char* def_p_vid_ext_path = NULL;
    int def_p_vid_ext_margin = 0;

    // help
    if (args_find(argc, argv, "--help,-h")) {
        fprintf(stderr,
                "  --vid-in-path       Path to video file or to an images sequence                            [%s]\n",
                def_p_vid_in_path ? def_p_vid_in_path : "NULL");
        fprintf(stderr,
                "  --vid-in-start      Start frame id (included) in the video                                 [%d]\n",
                def_p_vid_in_start);
        fprintf(stderr,
                "  --vid-in-stop       Stop frame id (included) in the video (if set to 0, read entire video) [%d]\n",
                def_p_vid_in_stop);
        fprintf(stderr,
                "  --vid-in-skip       Number of frames to skip                                               [%d]\n",
                def_p_vid_in_skip);
        fprintf(stderr,
                "  --vid-in-buff       Bufferize all the video in global memory before executing the chain        \n");
        fprintf(stderr,
                "  --vid-in-threads    Select the number of threads to use to decode video input (in ffmpeg)  [%d]\n",
                def_p_vid_in_threads);
        fprintf(stderr,
                "  --vid-in-dec        Select video decoder ('FFMPEG-IO', 'RAW-STREAM' or 'VCODECS-IO')       [%s]\n",
                def_p_vid_in_dec);
        fprintf(stderr,
                "  --vid-in-dec-hw     Select video decoder hardware acceleration ('NONE', 'NVDEC', 'VIDTB')  [%s]\n",
                def_p_vid_in_dec_hw);
        fprintf(stderr,
                "  --vid-in-dbg        Print ffmpeg command line                                                  \n");
        fprintf(stderr,
                "  --vid-in-opt        Add ffmpeg options to decode input video sequence                      [%s]\n",
                def_p_vid_in_opt ? def_p_vid_in_opt : "NULL");
        fprintf(stderr,
                "  --ccl-impl          Select the CCL implementation to use ('LSLH' or 'LSLM')                [%s]\n",
                def_p_ccl_impl);
        fprintf(stderr,
                "  --ccl-hyst-lo       Minimum light intensity for hysteresis threshold (grayscale [0;255])   [%d]\n",
                def_p_ccl_hyst_lo);
        fprintf(stderr,
                "  --ccl-hyst-hi       Maximum light intensity for hysteresis threshold (grayscale [0;255])   [%d]\n",
                def_p_ccl_hyst_hi);
        fprintf(stderr,
                "  --ccl-fra-path      Path of the files for CC debug frames                                  [%s]\n",
                def_p_ccl_fra_path ? def_p_ccl_fra_path : "NULL");
#ifdef FMDT_OPENCV_LINK
        fprintf(stderr,
                "  --ccl-fra-id        Show the RoI/CC ids on the ouptut CC frames                                \n");
#endif
        fprintf(stderr,
                "  --cca-mag           Enable magnitude and saturation counter computations                       \n");
        fprintf(stderr,
                "  --cca-ell           Enable ellipse features computation                                        \n");
        fprintf(stderr,
                "  --cca-roi-max1      Maximum number of RoIs before hysteresis                               [%d]\n",
                def_p_cca_roi_max1);
        fprintf(stderr,
                "  --cca-roi-max2      Maximum number of RoIs after hysteresis                                [%d]\n",
                def_p_cca_roi_max2);
        fprintf(stderr,
                "  --mrp-s-min         Minimum surface of the CCs in pixels                                   [%d]\n",
                def_p_mrp_s_min);
        fprintf(stderr,
                "  --mrp-s-max         Maximum surface of the CCs in pixels                                   [%d]\n",
                def_p_mrp_s_max);
        fprintf(stderr,
                "  --knn-k             Maximum number of neighbors considered in k-NN algorithm               [%d]\n",
                def_p_knn_k);
        fprintf(stderr,
                "  --knn-d             Maximum distance in pixels between two images (in k-NN)                [%d]\n",
                def_p_knn_d);
        fprintf(stderr,
                "  --knn-s             Minimum surface ratio to match two CCs in k-NN                         [%f]\n",
                def_p_knn_s);
        fprintf(stderr,
                "  --mtn-no-reg        Disable image registration (for ground detection)                         \n");
        fprintf(stderr,
                "  --trk-ext-d         Search radius in pixels for CC extrapolation (piece-wise tracking)     [%d]\n",
                def_p_trk_ext_d);
        fprintf(stderr,
                "  --trk-ext-o         Maximum number of frames to extrapolate (linear) for lost objects      [%d]\n",
                def_p_trk_ext_o);
        fprintf(stderr,
                "  --trk-angle         Tracking max angle between two meteors at t-1 and t (in degree)        [%f]\n",
                def_p_trk_angle);
        fprintf(stderr,
                "  --trk-star-min      Minimum number of frames required to track a star                      [%d]\n",
                def_p_trk_star_min);
        fprintf(stderr,
                "  --trk-meteor-min    Minimum number of frames required to track a meteor                    [%d]\n",
                def_p_trk_meteor_min);
        fprintf(stderr,
                "  --trk-meteor-max    Maximum number of frames required to track a meteor                    [%d]\n",
                def_p_trk_meteor_max);
        fprintf(stderr,
                "  --trk-ddev          Multiplication factor of the standard deviation (CC error has to be        \n");
        fprintf(stderr,
                "                      higher than `ddev` x `std dev` to be considered in movement)           [%f]\n",
                def_p_trk_ddev);
        fprintf(stderr,
                "  --trk-ell-min       Minimum ellipse ratio to be considered as a meteor (0 = not used)      [%f]\n",
                def_p_trk_ell_min);
        fprintf(stderr,
                "  --trk-all           Tracks all object types (star, meteor or noise)                            \n");
        fprintf(stderr,
                "  --trk-no-angle      Disable angle criterion for meteor classification                          \n");
        fprintf(stderr,
                "  --trk-no-dir        Disable direction criterion for meteor classification                      \n");
        fprintf(stderr,
                "  --trk-roi-path      Path to the file containing the RoI ids for each track                 [%s]\n",
                def_p_trk_roi_path ? def_p_trk_roi_path : "NULL");
        fprintf(stderr,
                "  --trk-bb-path       Path to the file containing the bounding boxes (frame by frame)        [%s]\n",
                def_p_trk_bb_path ? def_p_trk_bb_path : "NULL");
        fprintf(stderr,
                "  --log-path          Path of the output statistics, only required for debugging purpose     [%s]\n",
                def_p_log_path ? def_p_log_path : "NULL");
        fprintf(stderr,
                "  --log-hexa          Print float values in hexadecimal in the logs                              \n");
        fprintf(stderr,
                "  --log-trk-end       Write the tracks table only once, in the log of the last frame (instead of \n"
                "                      in every frame log: required for long runs, compatible with fmdt-log-parser)\n");
        fprintf(stderr,
                "  --vid-out-path      Path to video file or to an images sequence to write the output        [%s]\n",
                def_p_vid_out_path ? def_p_vid_out_path : "NULL");
        fprintf(stderr,
                "  --vid-out-play      Show the output video in a SDL window                                      \n");
#ifdef FMDT_OPENCV_LINK
        fprintf(stderr,
                "  --vid-out-id        Draw the track ids on the ouptut video                                     \n");
        fprintf(stderr,
                "  --vid-out-frameid   Draw the frame id on the ouptut video                                      \n");
        fprintf(stderr,
                "  --vid-out-legend    Draw the legend on the ouptut video                                        \n");
#endif
        fprintf(stderr,
                "  --vid-out-no-bb     Do not draw the bounding boxes on the ouptut video                         \n");
        fprintf(stderr,
                "  --vid-out-dbg       Print ffmpeg command line                                                  \n");
        fprintf(stderr,
                "  --vid-out-codec     Specify ffmpeg codec to encode output video sequence                   [%s]\n",
                def_p_vid_out_codec ? def_p_vid_out_codec : "NULL");
        fprintf(stderr,
                "  --vid-out-opt       Add ffmpeg options to encode output video sequence                     [%s]\n",
                def_p_vid_out_opt ? def_p_vid_out_opt : "NULL");
        fprintf(stderr,
                "  --vid-out-color     Write the output in color (if the input is)                                \n");
        fprintf(stderr,
                "  --vid-ext-path      Path to video files or to image sequences to extract each meteor       [%s]\n",
                def_p_vid_ext_path ? def_p_vid_ext_path : "NULL");
        fprintf(stderr,
                "  --vid-ext-margin    Number of frames added before and after each extracted meteor          [%d]\n",
                def_p_vid_ext_margin);
        fprintf(stderr,
                "  --rt-stats          Display runtime statistics (executed tasks report)                         \n");
        fprintf(stderr,
                "  --rt-prb-path       Path of the output probe vales, only required for benchmarking purpose [%s]\n",
                def_p_out_probes ? def_p_out_probes : "NULL");
#ifdef FMDT_ENABLE_PIPELINE
        fprintf(stderr,
                "  --pip-threads       Number of threads for each stage of the pipeline                       [%s]\n",
                def_p_pip_threads);
        fprintf(stderr,
                "  --pip-sync          Synchronization buffer size between two consecutive pipeline stages    [%s]\n",
                def_p_pip_sync);
        fprintf(stderr,
                "  --pip-wait          Type of waiting between stages (1 = active, 0 = passive)               [%s]\n",
                def_p_pip_wait);
        fprintf(stderr,
                "  --pip-pin           Enable pinning of threads for each stage of the pipeline               [%s]\n",
                def_p_pip_pin);
        fprintf(stderr,
                "  --pip-pin-vals      Explicit pinning of threads (has no effect if --pip-pin == 0)          [%s]\n",
                def_p_pip_pin_vals);
#endif
        fprintf(stderr,
                "  --help, -h          This help                                                                  \n");
        fprintf(stderr,
                "  --version, -v       Print the version                                                          \n");
        exit(1);
    }

    // version
    if (args_find(argc, argv, "--version,-v")) {
#ifdef FMDT_ENABLE_PIPELINE
        version_print("detect-rt-opt-pip");
#else
        version_print("detect-rt-opt-seq");
#endif
        exit(0);
    }

    // parse arguments
    const char* p_vid_in_path = args_find_char(argc, argv, "--vid-in-path,--in-video", def_p_vid_in_path);
    const int p_vid_in_start = args_find_int_min(argc, argv, "--vid-in-start,--fra-start", def_p_vid_in_start, 0);
    const int p_vid_in_stop = args_find_int_min(argc, argv, "--vid-in-stop,--fra-end", def_p_vid_in_stop, 0);
    const int p_vid_in_skip = args_find_int_min(argc, argv, "--vid-in-skip,--fra-skip", def_p_vid_in_skip, 0);
    const int p_vid_in_buff = args_find(argc, argv, "--vid-in-buff,--video-buff");
    const int p_vid_in_loop = args_find_int_min(argc, argv, "--vid-in-loop,--video-loop", def_p_vid_in_loop, 1);
    const int p_vid_in_threads = args_find_int_min(argc, argv, "--vid-in-threads,--ffmpeg-threads", def_p_vid_in_threads, 0);
    const char* p_vid_in_dec = args_find_char(argc, argv, "--vid-in-dec", def_p_vid_in_dec);
    const char* p_vid_in_dec_hw = args_find_char(argc, argv, "--vid-in-dec-hw", def_p_vid_in_dec_hw);
    const int p_vid_in_dbg = args_find(argc, argv, "--vid-in-dbg");
    const char* p_vid_in_opt = args_find_char(argc, argv, "--vid-in-opt", def_p_vid_in_opt);
    const char* p_ccl_impl = args_find_char(argc, argv, "--ccl-impl", def_p_ccl_impl);
    const int p_ccl_hyst_lo = args_find_int_min_max(argc, argv, "--ccl-hyst-lo,--light-min", def_p_ccl_hyst_lo, 0, 255);
    const int p_ccl_hyst_hi = args_find_int_min_max(argc, argv, "--ccl-hyst-hi,--light-max", def_p_ccl_hyst_hi, 0, 255);
    const char* p_ccl_fra_path = args_find_char(argc, argv, "--ccl-fra-path,--out-frames", def_p_ccl_fra_path);
#ifdef FMDT_OPENCV_LINK
    const int p_ccl_fra_id = args_find(argc, argv, "--ccl-fra-id,--show-id");
#else
    const int p_ccl_fra_id = 0;
#endif
    const int p_cca_mag = args_find(argc, argv, "--cca-mag");
    const int p_cca_ell = args_find(argc, argv, "--cca-ell");
    const int p_cca_roi_max1 = args_find_int_min(argc, argv, "--cca-roi-max1", def_p_cca_roi_max1, 0);
    const int p_cca_roi_max2 = args_find_int_min(argc, argv, "--cca-roi-max2", def_p_cca_roi_max2, 0);
    const int p_mrp_s_min = args_find_int_min(argc, argv, "--mrp-s-min,--surface-min", def_p_mrp_s_min, 0);
    const int p_mrp_s_max = args_find_int_min(argc, argv, "--mrp-s-max,--surface-max", def_p_mrp_s_max, 0);
    const int p_knn_k = args_find_int_min(argc, argv, "--knn-k,-k", def_p_knn_k, 0);
    const int p_knn_d = args_find_int_min(argc, argv, "--knn-d,--max-dist", def_p_knn_d, 0);
    const float p_knn_s = args_find_float_min_max(argc, argv, "--knn-s,--min-ratio-s", def_p_knn_s, 0.f, 1.f);
    const int p_mtn_no_reg = args_find(argc, argv, "--mtn-no-reg,--gnd-detect");
    const int p_trk_ext_d = args_find_int_min(argc, argv, "--trk-ext-d,--r-extrapol", def_p_trk_ext_d, 0);
    const int p_trk_ext_o = args_find_int_min_max(argc, argv, "--trk-ext-o,--extrapol-order", def_p_trk_ext_o, 0, 255);
    const float p_trk_angle = args_find_float_min_max(argc, argv, "--trk-angle,--angle-max", def_p_trk_angle, 0.f, 360.f);
    const int p_trk_star_min = args_find_int_min(argc, argv, "--trk-star-min,--fra-star-min", def_p_trk_star_min, 2);
    const int p_trk_meteor_min = args_find_int_min(argc, argv, "--trk-meteor-min,--fra-meteor-min", def_p_trk_meteor_min, 2);
    const int p_trk_meteor_max = args_find_int_min(argc, argv, "--trk-meteor-max,--fra-meteor-max", def_p_trk_meteor_max, 2);
    const float p_trk_ddev = args_find_float_min(argc, argv, "--trk-ddev,--diff-dev", def_p_trk_ddev, 0.f);
    const float p_trk_ell_min = args_find_float_min(argc, argv, "--trk-ell-min", def_p_trk_ell_min, 0.f);
    const int p_trk_all = args_find(argc, argv, "--trk-all,--track-all");
    const int p_trk_no_angle = args_find(argc, argv, "--trk-no-angle");
    const int p_trk_no_dir = args_find(argc, argv, "--trk-no-dir");
    const char* p_trk_roi_path = args_find_char(argc, argv, "--trk-roi-path", def_p_trk_roi_path);
    const char* p_trk_bb_path = args_find_char(argc, argv, "--trk-bb-path,--out-bb", def_p_trk_bb_path);
    const char* p_log_path = args_find_char(argc, argv, "--log-path,--out-stats", def_p_log_path);
    const int p_log_hexa = args_find(argc, argv, "--log-hexa");
    const int p_log_trk_end = args_find(argc, argv, "--log-trk-end");
    const char* p_vid_out_path = args_find_char(argc, argv, "--vid-out-path", def_p_vid_out_path);
    const int p_vid_out_play = args_find(argc, argv, "--vid-out-play");
#ifdef FMDT_OPENCV_LINK
    const int p_vid_out_id = args_find(argc, argv, "--vid-out-id");
    const int p_vid_out_frameid = args_find(argc, argv, "--vid-out-frameid");
    const int p_vid_out_legend = args_find(argc, argv, "--vid-out-legend");
#else
    const int p_vid_out_id = 0;
    const int p_vid_out_frameid = 0;
    const int p_vid_out_legend = 0;
#endif
    const int p_vid_out_no_bb = args_find(argc, argv, "--vid-out-no-bb");
    const int p_vid_out_dbg = args_find(argc, argv, "--vid-out-dbg");
    const char* p_vid_out_codec = args_find_char(argc, argv, "--vid-out-codec", def_p_vid_out_codec);
    const char* p_vid_out_opt = args_find_char(argc, argv, "--vid-out-opt", def_p_vid_out_opt);
    const int p_vid_out_color = args_find(argc, argv, "--vid-out-color");
    const char* p_vid_ext_path     = args_find_char(argc, argv, "--vid-ext-path", def_p_vid_ext_path);
    const int p_vid_ext_margin     = args_find_int_min(argc, argv, "--vid-ext-margin", def_p_vid_ext_margin, 0);
    const int p_task_stats = args_find(argc, argv, "--rt-stats,--task-stats");
    const char* p_out_probes = args_find_char(argc, argv, "--rt-prb-path,--out-probes", def_p_out_probes);
#ifdef FMDT_ENABLE_PIPELINE
    vec_int_t p_pip_threads = args_find_vector_int(argc, argv, "--pip-threads", def_p_pip_threads);
    vec_int_t p_pip_sync = args_find_vector_int(argc, argv, "--pip-sync", def_p_pip_sync);
    vec_int_t p_pip_wait = args_find_vector_int(argc, argv, "--pip-wait", def_p_pip_wait);
    vec_int_t p_pip_pin = args_find_vector_int(argc, argv, "--pip-pin", def_p_pip_pin);
    vec2D_int_t p_pip_pin_vals = args_find_vector2D_int(argc, argv, "--pip-pin-vals", def_p_pip_pin_vals);
#endif

    // heading display
    printf("#  ---------------------\n");
    printf("# |          ----*      |\n");
    printf("# | --* FMDT-DETECT --* |\n");
    printf("# |   -------*          |\n");
    printf("#  ---------------------\n");
    printf("#\n");
    printf("# Parameters:\n");
    printf("# -----------\n");
    printf("#  * vid-in-path      = %s\n", p_vid_in_path);
    printf("#  * vid-in-start     = %d\n", p_vid_in_start);
    printf("#  * vid-in-stop      = %d\n", p_vid_in_stop);
    printf("#  * vid-in-skip      = %d\n", p_vid_in_skip);
    printf("#  * vid-in-buff      = %d\n", p_vid_in_buff);
    printf("#  * vid-in-loop      = %d\n", p_vid_in_loop);
    printf("#  * vid-in-threads   = %d\n", p_vid_in_threads);
    printf("#  * vid-in-dec       = %s\n", p_vid_in_dec);
    printf("#  * vid-in-dec-hw    = %s\n", p_vid_in_dec_hw);
    printf("#  * vid-in-dbg       = %d\n", p_vid_in_dbg);
    printf("#  * vid-in-opt       = %s\n", p_vid_in_opt);
    printf("#  * ccl-impl         = %s\n", p_ccl_impl);
    printf("#  * ccl-hyst-lo      = %d\n", p_ccl_hyst_lo);
    printf("#  * ccl-hyst-hi      = %d\n", p_ccl_hyst_hi);
    printf("#  * ccl-fra-path     = %s\n", p_ccl_fra_path);
#ifdef FMDT_OPENCV_LINK
    printf("#  * ccl-fra-id       = %d\n", p_ccl_fra_id);
#endif
    printf("#  * cca-mag          = %d\n", p_cca_mag);
    printf("#  * cca-ell          = %d\n", p_cca_ell);
    printf("#  * cca-roi-max1     = %d\n", p_cca_roi_max1);
    printf("#  * cca-roi-max2     = %d\n", p_cca_roi_max2);
    printf("#  * mrp-s-min        = %d\n", p_mrp_s_min);
    printf("#  * mrp-s-max        = %d\n", p_mrp_s_max);
    printf("#  * knn-k            = %d\n", p_knn_k);
    printf("#  * knn-d            = %d\n", p_knn_d);
    printf("#  * knn-s            = %1.3f\n", p_knn_s);
    printf("#  * mtn-no-reg       = %d\n", p_mtn_no_reg);
    printf("#  * trk-ext-d        = %d\n", p_trk_ext_d);
    printf("#  * trk-ext-o        = %d\n", p_trk_ext_o);
    printf("#  * trk-angle        = %f\n", p_trk_angle);
    printf("#  * trk-star-min     = %d\n", p_trk_star_min);
    printf("#  * trk-meteor-min   = %d\n", p_trk_meteor_min);
    printf("#  * trk-meteor-max   = %d\n", p_trk_meteor_max);
    printf("#  * trk-ddev         = %4.2f\n", p_trk_ddev);
    printf("#  * trk-ell-min      = %f\n", p_trk_ell_min);
    printf("#  * trk-all          = %d\n", p_trk_all);
    printf("#  * trk-no-angle     = %d\n", p_trk_no_angle);
    printf("#  * trk-no-dir       = %d\n", p_trk_no_dir);
    printf("#  * trk-roi-path     = %s\n", p_trk_roi_path);
    printf("#  * trk-bb-path      = %s\n", p_trk_bb_path);
    printf("#  * log-path         = %s\n", p_log_path);
    printf("#  * log-hexa         = %d\n", p_log_hexa);
    printf("#  * log-trk-end      = %d\n", p_log_trk_end);
    printf("#  * vid-out-path     = %s\n", p_vid_out_path);
    printf("#  * vid-out-play     = %d\n", p_vid_out_play);
#ifdef FMDT_OPENCV_LINK
    printf("#  * vid-out-id       = %d\n", p_vid_out_id);
    printf("#  * vid-out-frameid  = %d\n", p_vid_out_frameid);
    printf("#  * vid-out-legend   = %d\n", p_vid_out_legend);
#endif
    printf("#  * vid-out-no-bb    = %d\n", p_vid_out_no_bb);
    printf("#  * vid-out-dbg      = %d\n", p_vid_out_dbg);
    printf("#  * vid-out-codec    = %s\n", p_vid_out_codec);
    printf("#  * vid-out-opt      = %s\n", p_vid_out_opt);
    printf("#  * vid-out-color    = %d\n", p_vid_out_color);
    printf("#  * vid-ext-path     = %s\n", p_vid_ext_path);
    printf("#  * vid-ext-margin   = %d\n", p_vid_ext_margin);
    printf("#  * rt-stats         = %d\n", p_task_stats);
    printf("#  * rt-prb-path      = %s\n", p_out_probes);
#ifdef FMDT_ENABLE_PIPELINE
    char str_pip_threads[50], str_pip_sync[50], str_pip_wait[50], str_pip_pin[50], str_pip_pin_vals[50];
    args_convert_int_vector_to_string(p_pip_threads, str_pip_threads, sizeof(str_pip_threads));
    args_convert_int_vector_to_string(p_pip_sync, str_pip_sync, sizeof(str_pip_sync));
    args_convert_int_vector_to_string(p_pip_wait, str_pip_wait, sizeof(str_pip_wait));
    args_convert_int_vector_to_string(p_pip_pin, str_pip_pin, sizeof(str_pip_pin));
    args_convert_int_vector2D_to_string(p_pip_pin_vals, str_pip_pin_vals, sizeof(str_pip_pin_vals));
    printf("#  * pip-threads      = %s\n", str_pip_threads);
    printf("#  * pip-sync         = %s\n", str_pip_sync);
    printf("#  * pip-wait         = %s\n", str_pip_wait);
    printf("#  * pip-pin          = %s\n", str_pip_pin);
    printf("#  * pip-pin-vals     = %s\n", str_pip_pin_vals);
#endif
    printf("#\n");
#ifdef FMDT_ENABLE_PIPELINE
    printf("#  * Runtime mode     = Pipeline\n");
#else
    printf("#  * Runtime mode     = Sequence\n");
#endif
    printf("#\n");

    // arguments checking
    if (!p_vid_in_path) {
        fprintf(stderr, "(EE) '--vid-in-path' is missing\n");
        exit(1);
    }
    if (p_trk_meteor_max < p_trk_meteor_min) {
        fprintf(stderr, "(EE) '--trk-meteor-max' has to be bigger than '--trk-meteor-min'\n");
        exit(1);
    }
    if (p_vid_in_stop && p_vid_in_stop < p_vid_in_start) {
        fprintf(stderr, "(EE) '--vid-in-stop' has to be higher than '--vid-in-start'\n");
        exit(1);
    }
    if (p_ccl_hyst_lo > p_ccl_hyst_hi) {
        fprintf(stderr, "(EE) '--ccl-hyst-hi' has to be higher than '--ccl-hyst-lo'\n");
        exit(1);
    }
#ifndef FMDT_ENABLE_PIPELINE
    if (p_out_probes)
        fprintf(stderr, "(WW) Using '--rt-prb-path' without pipeline is not very useful...\n");
#endif
#ifdef FMDT_OPENCV_LINK
    if (p_ccl_fra_id && !p_ccl_fra_path)
        fprintf(stderr, "(WW) '--ccl-fra-id' has to be combined with the '--ccl-fra-path' parameter\n");
#endif
    if (p_cca_mag && !p_log_path)
        fprintf(stderr, "(WW) '--cca-mag' has to be combined with the '--log-path' parameter\n");
    if (p_cca_ell && !p_log_path && !p_trk_ell_min)
        fprintf(stderr, "(WW) '--cca-ell' has to be combined with the '--log-path' or the '--trk-ell-min' parameter\n");
    if (p_trk_ell_min && !p_cca_ell)
        fprintf(stderr, "(WW) '--trk-ell-min' has no effect without the '--cca-ell' parameter\n");

    // -------------------------------- //
    // -- GLOBAL DATA INITIALISATION -- //
    // -------------------------------- //

    spu::tools::Signal_handler::init(); // catch "Ctrl+c" signal interruption
    std::chrono::time_point<std::chrono::steady_clock> t_start_alloc_init = std::chrono::steady_clock::now();
    tracking_init_global_data();

    // ---------------- //
    // -- ALLOCATION -- //
    // ---------------- //

    // objects allocation
    const bool draw_validation = false;
    const size_t b = 1; // image border
    size_t i0, i1, j0, j1;
    Video video(p_vid_in_path, p_vid_in_start, p_vid_in_stop, p_vid_in_skip, p_vid_in_buff, p_vid_in_threads, b,
                video_str_to_enum(p_vid_in_dec), video_hwaccel_str_to_enum(p_vid_in_dec_hw), PIXFMT_GRAY8,
                p_vid_in_dbg, p_vid_in_opt);
    i0 = video.get_i0();
    i1 = video.get_i1();
    j0 = video.get_j0();
    j1 = video.get_j1();
    video.set_loop_size(p_vid_in_loop);

    const bool no_init_labels = true;
    CCL_threshold_features lsl(i0, i1, j0, j1, b, p_ccl_hyst_lo, p_cca_roi_max1, CCL_str_to_enum(p_ccl_impl),
                               no_init_labels);
    lsl.set_custom_name("CCL_thr_ftr");
    const uint8_t no_labels_zeros_init = !p_ccl_fra_path && !p_cca_mag;
    Features_merger_CCL_HI_v3 merger(i0, i1, j0, j1, b, p_mrp_s_min, p_mrp_s_max, p_ccl_hyst_hi, no_labels_zeros_init,
                                     p_cca_roi_max1, p_cca_roi_max2);
    merger.set_custom_name("Merger");
    Features_labels_zero_init labels0(i0, i1, j0, j1, b, p_cca_roi_max1);
    labels0.set_custom_name("Labels0");
    Features_magnitude magnitude(i0, i1, j0, j1, b, p_cca_roi_max2);
    magnitude.set_custom_name("Magnitude");
    Features_ellipse ellipse(p_cca_roi_max2);
    ellipse.set_custom_name("Ellipse");
    kNN_matcher matcher(p_knn_k, p_knn_d, p_knn_s, p_cca_roi_max2);
    Motion motion(p_cca_roi_max2, p_mtn_no_reg);
    motion.set_custom_name("Motion");
    Tracking tracking(p_trk_ext_d, p_trk_angle, p_trk_ddev, p_trk_all, p_trk_star_min, p_trk_meteor_min,
                      p_trk_meteor_max, p_trk_roi_path || p_vid_out_play || p_vid_out_path || p_vid_ext_path, p_trk_ext_o, p_knn_s,
                      p_trk_ell_min, p_cca_roi_max2, !p_trk_no_angle, !p_trk_no_dir);
    spu::module::Delayer<uint8_t> delayer_RoIs_basic(p_cca_roi_max2 * sizeof(RoI_basic_t), 0);
    spu::module::Delayer<uint8_t> delayer_RoIs_magn(p_cca_roi_max2 * sizeof(RoI_magn_t), 0);
    spu::module::Delayer<uint8_t> delayer_RoIs_elli(p_cca_roi_max2 * sizeof(RoI_elli_t), 0);
    spu::module::Delayer<uint32_t> delayer_n_RoIs(1, 0);
    delayer_RoIs_basic.set_custom_name("D<RoIs_base>");
    delayer_RoIs_magn.set_custom_name("D<RoIs_mag>");
    delayer_RoIs_elli.set_custom_name("D<RoIs_ell>");
    delayer_n_RoIs.set_custom_name("D<n_RoIs>");
    Logger_RoIs log_RoIs(p_log_path ? p_log_path : "", p_vid_in_start, p_vid_in_skip, p_cca_roi_max2,
                         tracking.get_data(), p_cca_mag, p_cca_mag, p_cca_ell, p_log_hexa);
    Logger_kNN log_kNN(p_log_path ? p_log_path : "", p_vid_in_start, p_cca_roi_max2, p_log_hexa);
    Logger_motion log_motion(p_log_path ? p_log_path : "", p_vid_in_start, p_log_hexa);
    log_motion.set_custom_name("Logger_motio");
    Logger_tracks log_track(p_log_path ? p_log_path : "", p_vid_in_start, tracking.get_data(), p_log_hexa,
                            p_log_trk_end);
    log_track.set_custom_name("Logger_trk");
    std::unique_ptr<Logger_frame> log_frame;
    if (p_ccl_fra_path)
        log_frame.reset(new Logger_frame(p_ccl_fra_path, p_vid_in_start, p_ccl_fra_id, i0, i1, j0, j1, b,
                                         p_cca_roi_max2));

    std::unique_ptr<Video> video_rgb;
    std::unique_ptr<Image_compute> image_compute;
    std::unique_ptr<Framebuffer> framebuffer;
    if (p_vid_out_play || p_vid_out_path || p_vid_ext_path) {
        // `--vid-ext-margin` frames more are needed to start the meteor sequences before the meteors
        const size_t size      = MAX(p_trk_star_min, p_trk_meteor_min + p_trk_meteor_max) +
                                 (p_vid_ext_path ? (size_t)p_vid_ext_margin : 0);
        const size_t height    = i1 - i0 + 1;
        const size_t width     = j1 - j0 + 1;
        const size_t n_threads = 1;

        framebuffer.reset(new Framebuffer(size, height, width, b , p_vid_in_skip, PIXFMT_RGB24, p_cca_roi_max2));

        if (p_vid_out_play)
            framebuffer->register_display(n_threads, video_str_to_enum(p_vid_in_dec), p_vid_out_dbg, p_vid_out_codec,
                                          p_vid_out_opt);
        if (p_vid_out_path)
            framebuffer->register_write(p_vid_out_path, 0, n_threads, video_str_to_enum(p_vid_in_dec), p_vid_out_dbg,
                                        p_vid_out_codec, p_vid_out_opt);
        if (p_vid_ext_path)
            framebuffer->register_extractor(p_vid_ext_path, 15, n_threads, video_str_to_enum(p_vid_in_dec), tracking,
                                            (size_t)p_vid_ext_margin);
        if (p_vid_out_frameid)
            framebuffer->register_draw_frame_id();
        if (p_vid_out_legend)
            framebuffer->register_draw_legend(&draw_validation);
        if (!p_vid_out_no_bb)
            framebuffer->register_draw_boxes(tracking, &p_vid_out_id);

        if (p_vid_out_color)
            video_rgb.reset(new Video(p_vid_in_path, p_vid_in_start, p_vid_in_stop, p_vid_in_skip, p_vid_in_buff, p_vid_in_threads, b,
                                  video_str_to_enum(p_vid_in_dec), video_hwaccel_str_to_enum(p_vid_in_dec_hw), PIXFMT_RGB24,
                                  p_vid_in_dbg, p_vid_in_opt));
        else
            image_compute.reset(new Image_compute(i0, i1, j0, j1, b));
    }

    // create reporters and probes for the real-time probes file
    spu::tools::Reporter_probe rep_fra_stats("Frame Counter");
    spu::module::Probe_occurrence prb_fra_id("ID");
    rep_fra_stats.register_probes({ &prb_fra_id });

    spu::tools::Reporter_probe rep_thr_stats("Throughput, latency", "and time");
    spu::module::Probe_throughput prb_thr_thr("FPS"); // only valid for sequence, invalid for pipeline
    spu::module::Probe_latency prb_thr_lat("LAT"); // only valid for sequence, invalid for pipeline
    spu::module::Probe_time prb_thr_time("TIME");
    rep_thr_stats.register_probes({ &prb_thr_thr, &prb_thr_lat, &prb_thr_time });

    spu::tools::Reporter_probe rep_timestamp_stats("Timestamps", "(in microseconds) [SX = stage X, B = begin, E = end]");
    const uint64_t mod = 1000000ul * 60ul * 10; // limit to 10 minutes timestamp
    spu::module::Probe_timestamp prb_ts_s1b(mod, "S1_B");
    spu::module::Probe_timestamp prb_ts_s1e(mod, "S1_E");
    spu::module::Probe_value<uint64_t> prb_ts_s2b(1, "S2_B");
    spu::module::Probe_value<uint64_t> prb_ts_s2e(1, "S2_E");
    spu::module::Probe_timestamp prb_ts_s3b(mod, "S3_B");
    spu::module::Probe_timestamp prb_ts_s3e(mod, "S3_E");
    rep_timestamp_stats.register_probes({ &prb_ts_s1b, &prb_ts_s1e, &prb_ts_s2b, &prb_ts_s2e, &prb_ts_s3b,
                                          &prb_ts_s3e });
    prb_ts_s2b.set_col_unit("(us)");
    prb_ts_s2e.set_col_unit("(us)");
    rep_timestamp_stats.set_cols_buff_size(200);

    spu::tools::Terminal_dump terminal_probes({ &rep_fra_stats, &rep_thr_stats, &rep_timestamp_stats });

    std::ofstream rt_probes_file;
    if (p_out_probes) {
        rt_probes_file.open(p_out_probes);
        rt_probes_file << "####################" << std::endl;
        rt_probes_file << "# Real-time probes #" << std::endl;
        rt_probes_file << "####################" << std::endl;
        terminal_probes.legend(rt_probes_file);
    }

    // create on-the-fly stateless modules to collect timestamps in the stage 2 (parallel) of the pipeline
    std::unique_ptr<spu::module::Stateless> ts_s2b(new spu::module::Stateless());
    ts_s2b->set_name("Timestamper");
    ts_s2b->set_short_name("Timestamper");
    auto &tsk = ts_s2b->create_task("exec");
    auto ts_out_val = ts_s2b->create_socket_out<uint64_t>(tsk, "out", 1);
    ts_s2b->create_codelet(tsk, [ts_out_val](spu::module::Module &m, spu::runtime::Task &t,
        const size_t frame_id) -> int {
        std::chrono::microseconds us = std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::steady_clock::now().time_since_epoch()
        );
        static_cast<uint64_t*>(t[ts_out_val].get_dataptr())[0] =
            mod ? (uint64_t)us.count() % mod : (uint64_t)us.count();
        return spu::runtime::status_t::SUCCESS;
    });
    std::unique_ptr<spu::module::Stateless> ts_s2e(ts_s2b->clone());
    ts_s2b->set_custom_name("Tsta<S2_B>");
    ts_s2e->set_custom_name("Tsta<S2_E>");

    // ------------------- //
    // -- TASKS BINDING -- //
    // ------------------- //

    if (p_out_probes) {
        video("generate") = prb_ts_s1b("probe");
        prb_ts_s1e("probe") = video("generate");
        (*ts_s2b)("exec") = video("generate");
        prb_ts_s2b["probe::in"] = (*ts_s2b)["exec::out"];
    }

    // step 1 + step 2: threshold low + CCL/CCA
    lsl["apply::in_img"] = video["generate::out_img"];

    // step 3: hysteresis threshold & surface filtering
    merger["merge::in_labels"] = lsl["apply::out_labels"];
    merger["merge::in_img"] = video["generate::out_img"];
    merger["merge::fwd_RoIs_basic"] = lsl["apply::out_RoIs_basic"];
    merger["merge::in_n_RoIs"] = lsl["apply::out_n_RoIs"];

    // put zeros in the first image of labels, this way the CCL doen not need to do it and it is 2x faster!
    labels0["zinit::fwd_labels"] = lsl["apply::out_labels"];
    labels0["zinit::in_RoIs_basic"] = lsl["apply::out_RoIs_basic"];
    labels0["zinit::in_n_RoIs"] = lsl["apply::out_n_RoIs"];
    labels0("zinit") = merger("merge");

    // step 3.5 : compute magnitude / ellipse for each RoI
    if (p_cca_mag) {
        magnitude["compute::in_img"] = video["generate::out_img"];
        magnitude["compute::in_labels"] = merger["merge::out_labels"];
        magnitude["compute::in_RoIs_basic"] = merger["merge::out_RoIs_basic"];
        magnitude["compute::in_n_RoIs"] = merger["merge::out_n_RoIs"];
    }
    if (p_cca_ell) {
        ellipse["compute::in_RoIs_basic"] = merger["merge::out_RoIs_basic"];
        ellipse["compute::in_n_RoIs"] = merger["merge::out_n_RoIs"];
    }

    if (p_out_probes) {
        (*ts_s2e)("exec") = labels0("zinit");
        prb_ts_s2e["probe::in"] = (*ts_s2e)["exec::out"];
        prb_ts_s3b("probe") = prb_ts_s2e("probe");
    }

    // step 3.5 : delayer => save t - 1 RoI statistics
    delayer_RoIs_basic("produce") = merger("merge");
    if (p_cca_mag)
        delayer_RoIs_magn("produce") = magnitude("compute");
    if (p_cca_ell)
        delayer_RoIs_elli("produce") = ellipse("compute");
    delayer_n_RoIs("produce") = merger("merge");

    // step 4: k-NN matching
    matcher["match::in_RoIs0_basic"] = delayer_RoIs_basic["produce::out"];
    matcher["match::in_n_RoIs0"] = delayer_n_RoIs["produce::out"];
    matcher["match::in_RoIs1_basic"] = merger["merge::out_RoIs_basic"];
    matcher["match::in_n_RoIs1"] = merger["merge::out_n_RoIs"];

    // step 5: motion estimation
    motion["compute::in_RoIs0_basic"] = delayer_RoIs_basic["produce::out"];
    motion["compute::in_RoIs1_basic"] = merger["merge::out_RoIs_basic"];
    motion["compute::in_RoIs1_asso"] = matcher["match::out_RoIs1_asso"];
    motion["compute::in_n_RoIs1"] = merger["merge::out_n_RoIs"];

    // step 6: tracking
    std::string perform_tsk = p_cca_ell ? "perform_elli" : "perform";
    tracking[perform_tsk + "::in_frame"] = video["generate::out_frame"];
    tracking[perform_tsk + "::in_RoIs_basic"] = merger["merge::out_RoIs_basic"];
    tracking[perform_tsk + "::in_RoIs_motion"] = motion["compute::out_RoIs1_motion"];
    tracking[perform_tsk + "::in_RoIs_asso"] = matcher["match::out_RoIs1_asso"];
    tracking[perform_tsk + "::in_n_RoIs"] = merger["merge::out_n_RoIs"];
    tracking[perform_tsk + "::in_motion_est"] = motion["compute::out_motion_est2"];
    if (p_cca_ell)
        tracking[perform_tsk + "::in_RoIs_elli"] = ellipse["compute::out_RoIs_elli"];

    delayer_RoIs_basic("memorize") = delayer_RoIs_basic("produce");
    delayer_RoIs_basic["memorize::in"] = merger["merge::out_RoIs_basic"];
    if (p_cca_mag) {
        delayer_RoIs_magn("memorize") = delayer_RoIs_magn("produce");
        delayer_RoIs_magn["memorize::in"] = magnitude["compute::out_RoIs_magn"];
    }
    if (p_cca_ell) {
        delayer_RoIs_elli("memorize") = delayer_RoIs_elli("produce");
        delayer_RoIs_elli["memorize::in"] = ellipse["compute::out_RoIs_elli"];
    }
    delayer_n_RoIs("memorize") = delayer_n_RoIs("produce");
    delayer_n_RoIs["memorize::in"] = merger["merge::out_n_RoIs"];

    if (p_log_path) {
        log_RoIs["write::in_RoIs0_basic"] = delayer_RoIs_basic["produce::out"];
        if (p_cca_mag)
            log_RoIs["write::in_RoIs0_magn"] = delayer_RoIs_magn["produce::out"];
        else
            log_RoIs["write::in_RoIs0_magn"] = magnitude["compute::out_RoIs_magn"].get_dataptr();
        if (p_cca_ell)
            log_RoIs["write::in_RoIs0_elli"] = delayer_RoIs_elli["produce::out"];
        else
            log_RoIs["write::in_RoIs0_elli"] = ellipse["compute::out_RoIs_elli"].get_dataptr();
        log_RoIs["write::in_n_RoIs0"] = delayer_n_RoIs["produce::out"];
        log_RoIs["write::in_RoIs1_basic"] = merger["merge::out_RoIs_basic"];
        if (p_cca_mag)
            log_RoIs["write::in_RoIs1_magn"] = magnitude["compute::out_RoIs_magn"];
        else
            log_RoIs["write::in_RoIs1_magn"] = magnitude["compute::out_RoIs_magn"].get_dataptr();
        if (p_cca_ell)
            log_RoIs["write::in_RoIs1_elli"] = ellipse["compute::out_RoIs_elli"];
        else
            log_RoIs["write::in_RoIs1_elli"] = ellipse["compute::out_RoIs_elli"].get_dataptr();
        log_RoIs["write::in_n_RoIs1"] = merger["merge::out_n_RoIs"];
        log_RoIs["write::in_frame"] = video["generate::out_frame"];

        log_kNN["write::in_data_nearest"] = matcher["match::out_data_nearest"];
        log_kNN["write::in_data_distances"] = matcher["match::out_data_distances"];
        log_kNN["write::in_data_conflicts"] = matcher["match::out_data_conflicts"];
        log_kNN["write::in_RoIs0_basic"] = delayer_RoIs_basic["produce::out"];
        log_kNN["write::in_RoIs0_asso"] = matcher["match::out_RoIs0_asso"];
        log_kNN["write::in_n_RoIs0"] = delayer_n_RoIs["produce::out"];
        log_kNN["write::in_RoIs1_motion"] = motion["compute::out_RoIs1_motion"];
        log_kNN["write::in_n_RoIs1"] = merger["merge::out_n_RoIs"];
        log_kNN["write::in_frame"] = video["generate::out_frame"];

        log_motion["write::in_motion_est1"] = motion["compute::out_motion_est1"];
        log_motion["write::in_motion_est2"] = motion["compute::out_motion_est2"];
        log_motion["write::in_frame"] = video["generate::out_frame"];

        log_track["write::in_frame"] = video["generate::out_frame"];
    }

    if (p_ccl_fra_path) {
        (*log_frame)["write::in_labels"] = merger["merge::out_labels"];
        (*log_frame)["write::in_RoIs_basic"] = merger["merge::out_RoIs_basic"];
        (*log_frame)["write::in_n_RoIs"] = merger["merge::out_n_RoIs"];
    }

    if (p_out_probes) {
        prb_fra_id  ("probe") = tracking(perform_tsk);
        prb_thr_thr ("probe") = tracking(perform_tsk);
        prb_thr_lat ("probe") = tracking(perform_tsk);
        prb_thr_time("probe") = tracking(perform_tsk);
        if (p_ccl_fra_path)
            prb_ts_s3e("probe") = (*log_frame)("write");
        else if (p_log_path)
            prb_ts_s3e("probe") = log_track("write");
        else
            prb_ts_s3e("probe") = prb_thr_time("probe");
    }

    if (framebuffer) {
        if (video_rgb) {
            (*video_rgb)("generate")                   = video("generate");
            (*framebuffer)["bufferize::fwd_img_rgb24"] = (*video_rgb)["generate::out_img"];
        } else {
            (*image_compute)["gray2rgb::fwd_img_gray8"] = video["generate::out_img"];
            (*image_compute)("gray2rgb")                = video("generate");
            (*framebuffer)["bufferize::fwd_img_rgb24"]  = (*image_compute)["gray2rgb::fwd_img_rgb24"];
        }

        (*framebuffer)["bufferize::in_frame_id"]   = video["generate::out_frame"];
        (*framebuffer)["bufferize::in_RoIs_basic"] = merger["merge::out_RoIs_basic"];
        (*framebuffer)["bufferize::in_n_RoIs"]     = merger["merge::out_n_RoIs"];
        (*framebuffer)("bufferize")                = tracking(perform_tsk);
    }

    // --------------------------------- //
    // -- CREATE SEQUENCE OR PIPELINE -- //
    // --------------------------------- //

    // determine the first task in the tasks graph
    spu::runtime::Task* first_task = nullptr;
    if (p_out_probes)
        first_task = &prb_ts_s1b("probe");
    else
        first_task = &video("generate");

#ifdef FMDT_ENABLE_PIPELINE
    // pipeline definition with separation stages
    std::vector<std::tuple<std::vector<spu::runtime::Task*>,
                           std::vector<spu::runtime::Task*>,
                           std::vector<spu::runtime::Task*>>> sep_stages;

    if (!p_out_probes) {
        sep_stages =
        { // pipeline stage 1
          std::make_tuple<std::vector<spu::runtime::Task*>, std::vector<spu::runtime::Task*>,
                          std::vector<spu::runtime::Task*>>(
            { &video("generate"), },
            { &video("generate"), },
            { /* no exclusions in this stage */ } ),
          // pipeline stage 2
          std::make_tuple<std::vector<spu::runtime::Task*>, std::vector<spu::runtime::Task*>,
                          std::vector<spu::runtime::Task*>>(
            { &lsl("apply"),
              &merger("merge"),
              &magnitude("compute"),
              &ellipse("compute") },
            { &merger("merge"),
              &magnitude("compute"),
              &ellipse("compute") },
            { /* no exclusions in this stage */ } ),
          // pipeline stage 3
          std::make_tuple<std::vector<spu::runtime::Task*>, std::vector<spu::runtime::Task*>,
                          std::vector<spu::runtime::Task*>>(
            { &delayer_RoIs_basic("produce"),
              &delayer_RoIs_magn("produce"),
              &delayer_RoIs_elli("produce"),
              &delayer_n_RoIs("produce"),
              &matcher("match"),
              &motion("compute"),
              &tracking(perform_tsk),
              &delayer_RoIs_basic("memorize"),
              &delayer_RoIs_magn("memorize"),
              &delayer_RoIs_elli("memorize"),
              &delayer_n_RoIs("memorize"), },
            { },
            { /* no exclusions in this stage */ } ),
        };
    } else {
        sep_stages =
        { // pipeline stage 1
          std::make_tuple<std::vector<spu::runtime::Task*>, std::vector<spu::runtime::Task*>,
                          std::vector<spu::runtime::Task*>>(
            { &prb_ts_s1b("probe"),
              &prb_ts_s1e("probe") },
            { &video("generate"), },
            { /* no exclusions in this stage */ } ),
          // pipeline stage 2
          std::make_tuple<std::vector<spu::runtime::Task*>, std::vector<spu::runtime::Task*>,
                          std::vector<spu::runtime::Task*>>(
            { &(*ts_s2b)("exec"),
              &lsl("apply"),
              &merger("merge"),
              &magnitude("compute"),
              &ellipse("compute") },
            { &merger("merge"),
              &magnitude("compute"),
              &ellipse("compute") },
            { &prb_ts_s2b("probe"),
              &prb_ts_s2e("probe"), } ),
          // pipeline stage 3
          std::make_tuple<std::vector<spu::runtime::Task*>, std::vector<spu::runtime::Task*>,
                          std::vector<spu::runtime::Task*>>(
            { &prb_ts_s2b("probe"),
              &prb_ts_s2e("probe"),
              &delayer_RoIs_basic("produce"),
              &delayer_RoIs_magn("produce"),
              &delayer_RoIs_elli("produce"),
              &delayer_n_RoIs("produce"),
              &matcher("match"),
              &motion("compute"),
              &tracking(perform_tsk),
              &delayer_RoIs_basic("memorize"),
              &delayer_RoIs_magn("memorize"),
              &delayer_RoIs_elli("memorize"),
              &delayer_n_RoIs("memorize"), },
            { },
            { /* no exclusions in this stage */ } ),
        };
    }

    // this is a lambda funtion to delete a task from the stages
    std::function<void(std::vector<std::tuple<std::vector<spu::runtime::Task*>,
                                              std::vector<spu::runtime::Task*>,
                                              std::vector<spu::runtime::Task*>>>&,
                       spu::runtime::Task*)> rm_task_from_pipeline =
        [](std::vector<std::tuple<std::vector<spu::runtime::Task*>,
                                  std::vector<spu::runtime::Task*>,
                                  std::vector<spu::runtime::Task*>>>& pipeline_stages,
                         spu::runtime::Task* task_to_remove)
        {
            for (size_t s = 0; s < pipeline_stages.size(); s++)
            {
                auto &cur_stage = pipeline_stages[s];
                auto &frst_tasks = std::get<0>(cur_stage);
                auto &last_tasks = std::get<1>(cur_stage);
                auto &excl_tasks = std::get<2>(cur_stage);
                frst_tasks.erase(std::remove(frst_tasks.begin(), frst_tasks.end(), task_to_remove), frst_tasks.end());
                last_tasks.erase(std::remove(last_tasks.begin(), last_tasks.end(), task_to_remove), last_tasks.end());
                excl_tasks.erase(std::remove(excl_tasks.begin(), excl_tasks.end(), task_to_remove), excl_tasks.end());
            }
        };

    // remove magnitude / ellipse tasks when not needed
    if (!p_cca_mag) {
        rm_task_from_pipeline(sep_stages, &magnitude("compute"));
        rm_task_from_pipeline(sep_stages, &delayer_RoIs_magn("produce"));
        rm_task_from_pipeline(sep_stages, &delayer_RoIs_magn("memorize"));
    }
    if (!p_cca_ell) {
        rm_task_from_pipeline(sep_stages, &ellipse("compute"));
        rm_task_from_pipeline(sep_stages, &delayer_RoIs_elli("produce"));
        rm_task_from_pipeline(sep_stages, &delayer_RoIs_elli("memorize"));
    }

    if (p_log_path) {
        std::get<0>(sep_stages[2]).push_back(&log_RoIs("write"));
        std::get<0>(sep_stages[2]).push_back(&log_kNN("write"));
        std::get<0>(sep_stages[2]).push_back(&log_motion("write"));
        std::get<0>(sep_stages[2]).push_back(&log_track("write"));
    }

    if (p_ccl_fra_path) {
        std::get<0>(sep_stages[2]).push_back(&(*log_frame)("write"));
    }

    if (framebuffer) {
        std::get<0>(sep_stages[2]).push_back(&(*framebuffer)("bufferize"));

        if (video_rgb)
            std::get<0>(sep_stages[0]).push_back(&(*video_rgb)("generate"));
        else
            std::get<0>(sep_stages[1]).push_back(&(*image_compute)("gray2rgb"));
    }

    std::get<0>(sep_stages[1]).push_back(&(labels0)("zinit"));

    spu::runtime::Pipeline sequence_or_pipeline({ first_task }, // first task of the sequence
                                                sep_stages,
                                                tools_convert_int_cvector_int_stdvector(p_pip_threads),
                                                tools_convert_int_cvector_int_stdvector(p_pip_sync),
                                                tools_convert_int_cvector_bool_stdvector(p_pip_wait),
                                                tools_convert_int_cvector_bool_stdvector(p_pip_pin),
                                                tools_convert_int_cvector2D_int_stdvector2D(p_pip_pin_vals));
#else
    spu::runtime::Sequence sequence_or_pipeline(*first_task, 1);
#endif

    // configuration of the sequence tasks
    for (auto& mod : sequence_or_pipeline.get_modules<spu::module::Module>(false))
        for (auto& tsk : mod->tasks) {
            tsk->set_debug(false); // disable the debug mode
            tsk->set_debug_limit(16); // display only the 16 first bits if the debug mode is enabled
            tsk->set_stats(p_task_stats); // enable the statistics
            // enable the fast mode (= disable the useless verifs in the tasks) if there is no debug and stats modes
            if (!tsk->is_debug() && !tsk->is_stats())
                tsk->set_fast(true);
        }

    std::ofstream fs("runtime_dag.dot");
    sequence_or_pipeline.export_dot(fs);

    // ---------------------------------- //
    // -- EXECUTE SEQUENCE OR PIPELINE -- //
    // ---------------------------------- //

    std::chrono::time_point<std::chrono::steady_clock> t_start;
    unsigned n_frames = 0;
    std::function<bool(const std::vector<const int*>&)> stop_condition =
        [&tracking, &n_frames, &terminal_probes, &rt_probes_file, &t_start] (const std::vector<const int*>& statuses) {
            if (statuses.back() != nullptr) {
                fprintf(stderr, "(II) Frame n°%4u", n_frames);
                unsigned n_stars = 0, n_meteors = 0, n_noise = 0;
                size_t n_tracks = tracking_count_objects(tracking.get_data()->tracks, &n_stars, &n_meteors, &n_noise);

                auto t_stop = std::chrono::steady_clock::now();
                auto time_duration =
                    (int64_t)std::chrono::duration_cast<std::chrono::microseconds>(t_stop - t_start).count();
                auto time_duration_sec = time_duration * 1e-6;
                n_frames++;
                fprintf(stderr, " -- Time = %6.3f sec", time_duration_sec);
                fprintf(stderr, " -- FPS = %4d", (int)(n_frames / time_duration_sec));
                fprintf(stderr, " -- Tracks = ['meteor': %3d, 'star': %3d, 'noise': %3d, 'total': %3lu]\r", n_meteors,
                        n_stars, n_noise, (unsigned long)n_tracks);
                fflush(stderr);
                if (rt_probes_file.is_open())
                    terminal_probes.temp_report(rt_probes_file);
            }
            return false;
        };

    std::chrono::time_point<std::chrono::steady_clock> t_stop_alloc_init = std::chrono::steady_clock::now();
    auto time_duration =
        (int64_t)std::chrono::duration_cast<std::chrono::microseconds>(t_stop_alloc_init - t_start_alloc_init).count();
    auto time_duration_sec = time_duration * 1e-6;
    printf("# Allocations and initialisations took %6.3f sec\n", time_duration_sec);

    printf("# The program is running...\n");

    if (p_out_probes) {
        // reset start time to NOW!
        prb_thr_thr.reset();
        prb_thr_lat.reset();
        prb_thr_time.reset();
    }

    t_start = std::chrono::steady_clock::now();
#ifdef FMDT_ENABLE_PIPELINE
    sequence_or_pipeline.exec({
        [] (const std::vector<const int*>& statuses) { return false; }, // stop condition stage 1
        [] (const std::vector<const int*>& statuses) { return false; }, // stop condition stage 2
        stop_condition});                                               // stop condition stage 3
#else
    sequence_or_pipeline.exec(stop_condition);
#endif
    auto t_stop = std::chrono::steady_clock::now();

    // ------------------- //
    // -- PRINT RESULTS -- //
    // ------------------- //

    if (rt_probes_file.is_open())
        terminal_probes.final_report(rt_probes_file);

    fprintf(stderr, "\n");

    if (p_trk_roi_path) {
        FILE* f = fopen(p_trk_roi_path, "w");
        if (f == NULL) {
            fprintf(stderr, "(EE) error while opening '%s'\n", p_trk_roi_path);
            exit(1);
        }
        tracking_tracks_RoIs_id_write(f, tracking.get_data()->tracks);
        fclose(f);
    }
    log_track.write_last(); // `--log-trk-end`
    tracking_tracks_write(stdout, tracking.get_data()->tracks);

    unsigned n_stars = 0, n_meteors = 0, n_noise = 0;
    size_t real_n_tracks = tracking_count_objects(tracking.get_data()->tracks, &n_stars, &n_meteors, &n_noise);
    printf("# Tracks statistics:\n");
    printf("# -> Processed frames = %4d\n", n_frames);
    printf("# -> Detected tracks = ['meteor': %3d, 'star': %3d, 'noise': %3d, 'total': %3lu]\n", n_meteors, n_stars,
           n_noise, (unsigned long)real_n_tracks);
    time_duration = (int64_t)std::chrono::duration_cast<std::chrono::microseconds>(t_stop - t_start).count();
    time_duration_sec = time_duration * 1e-6;
    printf("# -> Took %6.3f seconds (avg %d FPS)\n", time_duration_sec, (int)(n_frames / time_duration_sec));

    // display the statistics of the tasks (if enabled)
    if (p_task_stats) {
#ifdef FMDT_ENABLE_PIPELINE
        auto stages = sequence_or_pipeline.get_stages();
        for (size_t s = 0; s < stages.size(); s++) {
            const int n_threads = stages[s]->get_n_threads();
            std::cout << "#" << std::endl << "# Pipeline stage " << (s + 1) << " (" << n_threads << " thread(s)): "
                      << std::endl;
            spu::tools::Stats::show(stages[s]->get_tasks_per_types(), true, false);
        }
#else
        std::cout << "#" << std::endl;
        spu::tools::Stats::show(sequence_or_pipeline.get_tasks_per_types(), true, false);
#endif
    }

    // some frames have been buffered for the visualization, display or write these frames here
    if (framebuffer)
        framebuffer->flush();

#ifdef FMDT_ENABLE_PIPELINE
    // ----------
    // -- FREE --
    // ----------

    vector_free(p_pip_threads);
    vector_free(p_pip_sync);
    vector_free(p_pip_wait);
    vector_free(p_pip_pin);
    int size = vector_size(p_pip_pin_vals);
    for(int i = 0; i < size; i++)
        vector_free(p_pip_pin_vals[i]);
    vector_free(p_pip_pin_vals);
#endif

    printf("# End of the program, exiting.\n");

#ifdef FMDT_ENABLE_PIPELINE
    sequence_or_pipeline.unbind_adaptors();
#endif

    return EXIT_SUCCESS;
}
