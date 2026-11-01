
import asyncio
from bleak import BleakScanner, BleakClient

DEVICE_NAME = "Skateboard_ESP32"
COMMAND_UUID = "87654321-4321-4321-4321-cba987654321"

async def main():
    print("Searching for ESP32...")

    device = await BleakScanner.find_device_by_name(
        DEVICE_NAME, timeout=15.0
    )

    if device is None:
        print("ESP32 not found!")
        return

    print(f"Found: {device.name}")

    def on_disconnect(client):
        print("\nWARNING: Bluetooth disconnected!")

    async with BleakClient(
        device,
        disconnected_callback=on_disconnect
    ) as client:

        print("Connected!")
        print("Waiting 2 seconds for BLE connection to stabilize...")

        await asyncio.sleep(2)

        if not client.is_connected:
            print("Connection dropped during stabilization.")
            return

        print("Connection stable!")
        print("Commands: FORWARD, BRAKE, IDLE, EXIT")

        while client.is_connected:
            command = (await asyncio.to_thread(
                input, "\nEnter command: "
            )).strip().upper()

            if command == "EXIT":
                break

            if command not in ("FORWARD", "BRAKE", "IDLE"):
                print("Invalid command.")
                continue

            try:
                await client.write_gatt_char(
                    COMMAND_UUID,
                    command.encode("utf-8"),
                    response=False
                )
                print(f"{command} write completed")

            except Exception as e:
                print(f"Bluetooth write failed: {e}")
                print("Stopping test.")
                break

    print("Test finished.")

asyncio.run(main())
