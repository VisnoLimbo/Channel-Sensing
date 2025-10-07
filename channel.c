#include "contiki.h"
#include <stdio.h>
#ifndef TARGET_NATIVE
#include "cc2420.h" // For controlling the CC2420 radio
#endif

#define START_CHANNEL 11
#define STOP_CHANNEL 26
#define NUM_PASSES 10 // Number of passes to average RSSI values

void perform_channel_scan(int start_channel, int stop_channel, int num_passes);

PROCESS(channel_monitor_process, "Channel Monitor Process");
AUTOSTART_PROCESSES(&channel_monitor_process);

PROCESS_THREAD(channel_monitor_process, ev, data) {
  static struct etimer periodic_timer;

  PROCESS_BEGIN();

  // Set a timer that triggers every 3 seconds
  etimer_set(&periodic_timer, CLOCK_SECOND * 3);

#ifndef TARGET_NATIVE
  cc2420_init(); // Initialize the radio module
#endif

  while (1) {
    printf("\nStarting channel scan (start_channel=%d, stop_channel=%d, num_passes=%d)\n\n", START_CHANNEL, STOP_CHANNEL, NUM_PASSES);
    perform_channel_scan(START_CHANNEL, STOP_CHANNEL, NUM_PASSES);

    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&periodic_timer));
    etimer_reset(&periodic_timer);
  }

  PROCESS_END();
}

// Function to perform RSSI-based channel scan
void perform_channel_scan(int start_channel, int stop_channel, int num_passes) {
  int signal_strength[stop_channel - start_channel + 1];

#ifndef TARGET_NATIVE
  cc2420_on(); // Power on the radio
#endif

  // Loop over each channel and measure RSSI
  for (int channel = start_channel; channel <= stop_channel; channel++) {
    int accumulated_rssi = 0; // RSSI accumulator

#ifndef TARGET_NATIVE
    cc2420_set_channel(channel); // Set radio to the specified channel
#endif

    // Accumulate RSSI readings
    for (int pass = 0; pass < num_passes; pass++) {
#ifndef TARGET_NATIVE
      int rssi_value = cc2420_rssi() - 45; // Convert RSSI to dBm
#else
      int rssi_value = -100; // Placeholder for testing without hardware
#endif
      accumulated_rssi += rssi_value;
    }

    // Calculate average RSSI for the channel
    signal_strength[channel - start_channel] = accumulated_rssi / num_passes;
  }

#ifndef TARGET_NATIVE
  cc2420_off(); // Power off the radio
#endif

  // Find the optimal channel with the least interference
  printf("Channel scan results:\n");
  int best_signal = signal_strength[0];
  int optimal_channel = start_channel;
  for (int i = 0; i <= (stop_channel - start_channel); i++) {
    if (signal_strength[i] < best_signal) {
      best_signal = signal_strength[i];
      optimal_channel = i + start_channel;
    }
    printf("\tChannel %d: %d dBm (average)\n", i + start_channel, signal_strength[i]);
  }
  printf("Optimal channel: Channel %d (%d dBm)\n\n", optimal_channel, best_signal);

#ifndef TARGET_NATIVE
  cc2420_set_channel(optimal_channel); // Set the radio to the optimal channel
#endif
}
