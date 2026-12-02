# C++ Stock Market Order Matching Engine

A high-performance, multithreaded stock market order matching engine built with C++17, featuring real-time order processing, cross-platform UDP multicasting, and lock-free data structures.

## 🚀 Features

- **High-Performance Order Matching**: Price-time priority algorithm with sub-millisecond processing
- **Real-Time Market Data**: UDP multicast distribution of order updates and trade messages
- **Multithreaded Architecture**: Lock-free queues for maximum throughput
- **Cross-Platform Support**: Works on both Linux and Windows
- **Multi-Security Trading**: Supports up to 100 securities simultaneously
- **Professional Logging**: Thread-safe asynchronous logging system

## 🏗️ Architecture

### Core Components

| Component | Description |
|-----------|-------------|
| **OrderGenerator** | Generates realistic market orders for testing and simulation |
| **OrderMatchingEngine** | Core matching logic with price-time priority order books |
| **Publisher** | UDP multicast distribution of market data |
| **LockFreeQueue** | High-performance inter-thread communication |
| **Logger** | Thread-safe singleton logging system |

### Threading Model

```
┌─────────────────┐    ┌──────────────────┐    ┌─────────────────┐
│  Order          │    │  Order           │    │  Market Data    │
│  Generation     │───▶│  Matching        │───▶│  Publishing     │
│  Thread         │    │  Thread          │    │  Thread         │
└─────────────────┘    └──────────────────┘    └─────────────────┘
         │                       │                       │
         └───────────────────────┼───────────────────────┘
                                 ▼
                        ┌─────────────────┐
                        │  Logging        │
                        │  Thread         │
                        └─────────────────┘
```

## 🛠️ Building and Running

### Prerequisites

- **C++17 compatible compiler** (GCC 7+, Clang 5+, MSVC 2017+)
- **Make** build system
- **pthread** library (Linux/Unix)

### Build Instructions

```bash
# Clean and build
make clean && make

# Run the trading engine
./trading_engine
```

### Cross-Platform Building

**Linux/Unix:**
```bash
g++ -std=c++17 -Wall -Wextra -O2 -pthread *.cpp -o trading_engine
```

**Windows (MinGW):**
```bash
g++ -std=c++17 -Wall -Wextra -O2 -lws2_32 *.cpp -o trading_engine.exe
```

## 🔧 Configuration

### Network Settings
- **Multicast IP**: `239.255.255.250`
- **Port**: `12345`
- **Protocol**: UDP

### System Parameters
- **Maximum Securities**: 100
- **Order ID Range**: 1000-9999
- **Price Range**: $10.00 - $200.00
- **Quantity Range**: 100 - 10,000 shares

## 📊 Message Types

| Message Type | Description | When Sent |
|-------------|-------------|-----------|
| `NEW_ORDER` | New order placement | Order added to book |
| `MODIFY_ORDER` | Order modification | Price/quantity changed |
| `CANCEL_ORDER` | Order cancellation | Order removed from book |
| `TRADE_MESSAGE` | Trade execution | Orders matched |

## 🚦 Usage Example

```cpp
// Initialize components
LockFreeQueue<Order> orderQueue;
LockFreeQueue<MulticastMessage> publishQueue;

// Create trading engine components
OrderGenerator generator(&orderQueue, 100);          // 100 securities
OrderMatchingEngine engine(&orderQueue, &publishQueue);
Publisher publisher(&publishQueue, "239.255.255.250", 12345);

// Start all components
publisher.start();
engine.start();
generator.start();

// Engine runs until interrupted (Ctrl+C)
```

## 📈 Performance Characteristics

- **Order Processing**: ~1000+ orders/second
- **Latency**: Sub-millisecond order matching
- **Memory Usage**: Lock-free, minimal allocation
- **Network**: Real-time UDP multicast distribution
- **Threading**: Zero-lock contention design

## 🔍 Monitoring and Logging

### Real-Time Statistics
```
=== Trading Engine Statistics ===
Generated Orders:   1500
Processed Orders:   1420
Executed Trades:    47
Published Messages: 1420
Current Seq Num:    1420
===================================
```

### Log Levels
- `DEBUG`: Detailed execution flow
- `INFO`: General operational messages
- `WARN`: Non-critical issues
- `ERROR`: Critical system errors

### Sample Log Output
```
[2025-01-23 13:21:26.763] [INFO ] Trading engine is running. Press Ctrl+C to stop.
[2025-01-23 13:21:26.764] [INFO ] Publisher sent NEW_ORDER for Security=48
[2025-01-23 13:21:26.859] [INFO ] MatchingEngine processed: MODIFY order ID=1000
[2025-01-23 13:21:26.891] [INFO ] Publisher sent CANCEL_ORDER for Security=48
```

## 🌐 Cross-Platform Support

### Automatic Platform Detection
The system automatically detects the operating system and uses the appropriate networking implementation:

- **Linux/Unix**: Uses BSD sockets (`sys/socket.h`, `netinet/in.h`)
- **Windows**: Uses Winsock2 (`winsock2.h`, `ws2tcpip.h`)

### Conditional Compilation
```cpp
#ifdef _WIN32
    // Windows-specific implementation
    WindowsMulticaster multicaster;
#else
    // Linux/Unix implementation
    LinuxMulticaster multicaster;
#endif
```

## 🔒 Thread Safety

- **Lock-Free Queues**: Atomic operations for inter-thread communication
- **Singleton Logger**: Thread-safe logging with private constructor
- **Order Books**: Thread-safe access with proper synchronization
- **Graceful Shutdown**: Signal handling for clean termination

## 📋 Order Lifecycle

```
NEW_ORDER ──┐
            ├─► Order Book ──► MATCHING ──► TRADE_MESSAGE
MODIFY ─────┤                     │
            │                     ▼
CANCEL ─────┘                 NO_MATCH ──► QUEUED
```

## 🧪 Testing and Simulation

### Market Simulation
- Random order generation across multiple securities
- Realistic price movements and trading patterns
- Configurable order types and frequencies

### Performance Testing
```bash
# Run with custom parameters
./trading_engine --securities 50 --duration 300s
```

## 🤝 Contributing

1. Ensure C++17 compliance
2. Follow existing code style and patterns
3. Add appropriate logging for new features
4. Test on both Linux and Windows platforms
5. Update documentation for new components

## 📝 License

This project is designed for educational and testing purposes. Please ensure compliance with applicable financial regulations for production use.

## 🆘 Troubleshooting

### Common Issues

**Build Errors:**
- Ensure C++17 compiler support
- Check pthread library availability (Linux)
- Verify Winsock2 linking (Windows)

**Runtime Issues:**
- Check multicast network permissions
- Verify UDP port 12345 availability
- Ensure sufficient system resources for threading

**Cross-Platform:**
- Use conditional compilation guards
- Test on target platforms
- Check platform-specific dependencies

## 📊 System Requirements

| Requirement | Minimum | Recommended |
|------------|---------|-------------|
| **CPU** | Dual-core 2.0GHz | Quad-core 3.0GHz+ |
| **RAM** | 512MB | 2GB+ |
| **Network** | UDP multicast support | Gigabit Ethernet |
| **OS** | Linux/Windows | Any modern distribution |

---

**Built with C++17 • High-Performance Trading Technology • Cross-Platform Compatibility**