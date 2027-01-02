#ifndef TESTING_TEST_RUNNER_H
#define TESTING_TEST_RUNNER_H

#if OC_ENABLE_TEST_SUITE

// Parse test-harness CLI flags:
//   --test-suite <name>       (police1 | botanicc | test_gym)
//   --test-out <dir>          (output directory for JSON + frames/ + av/, default "test_out")
//   --test-hidden             (keep SDL window hidden; captures directly from offscreen scene FBO)
//   --test-mute               (silence speaker output while preserving MFX_voice_still_playing)
//   --test-record-av          (capture 60fps TGA + 44100Hz stereo WAV via OpenAL Soft loopback for fall demos)
//   --test-map <path>         (optional .ucm override, e.g. levels/test_gym.ucm)
//   --test-landmarks <path>   (optional JSON landmarks file for test_gym)
//   --test-scenario <id>      (optional single scenario filter)
void TEST_RUNNER_parse_cli(int argc, char* argv[]);

bool TEST_RUNNER_active(void);
bool TEST_RUNNER_is_hidden(void);
bool TEST_RUNNER_is_muted(void);
bool TEST_RUNNER_record_av_enabled(void);
bool TEST_RUNNER_use_audio_loopback(void);
bool TEST_RUNNER_finished(void);
bool TEST_RUNNER_needs_level_reload(void);
int TEST_RUNNER_exit_code(void);

// Mission .ucm path for the active suite (e.g. "levels/police1.ucm").
const char* TEST_RUNNER_mission_path(void);

// Lifecycle hooks invoked from game_loop() when TEST_RUNNER_active() is true.
void TEST_RUNNER_on_level_loaded(void);
void TEST_RUNNER_before_tick(void);
void TEST_RUNNER_after_tick(void);

// Frame render & capture controls.
bool TEST_RUNNER_wants_render(void);
bool TEST_RUNNER_wants_capture(void);
bool TEST_RUNNER_wants_av_record(void);
void TEST_RUNNER_capture_frame(void);
void TEST_RUNNER_capture_av_frame(int sub_frame);
void TEST_RUNNER_advance_idle_audio(void);

// Emit <test-out>/results_<suite>.json once all scenarios finish.
void TEST_RUNNER_write_results(void);

#endif // OC_ENABLE_TEST_SUITE

#endif // TESTING_TEST_RUNNER_H
