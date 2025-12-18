# Bitcoin Block File Reader

A C++ command-line tool for parsing and analyzing Bitcoin blockchain data from raw block files. This tool is compatible with Bitcoin Core and can be used to extract block information and output it in JSON format.

## Requirements

- **Bitcoin Core** data directory containing block files
- **CMake** 3.20 or higher
- **C++17** compatible compiler (GCC 7+, Clang 5+, MSVC 2017+)
- **LevelDB** library
- **Snappy** compression library (usually bundled with LevelDB)

## Features

- **Get Block by Hash**: Retrieve block information using block hash
- **Get Block by Height**: Retrieve block at specific blockchain height
- **Get Block Count**: Retrieve the current block count (height) of the chain
- **Get Index Info**: Retrieve transaction index information
- **Get Raw Transaction**: Retrieve raw transaction data (supports verbose JSON)
- **Verify Index**: Verify the integrity of the block index database
- **List Blocks**: List blocks in the blockchain
- **Bitcoin Core Compatibility**: Uses Bitcoin Core-compatible data structures and serialization
- **JSON Output**: Clean, structured JSON output for easy integration

### Installing Dependencies

**macOS (using Homebrew):**

```bash
brew install cmake leveldb
```

**Ubuntu/Debian:**

```bash
sudo apt-get update
sudo apt-get install cmake build-essential libleveldb-dev libsnappy-dev
```

**CentOS/RHEL/Fedora:**

```bash
sudo yum install cmake gcc-c++ leveldb-devel snappy-devel
# or for newer versions:
sudo dnf install cmake gcc-c++ leveldb-devel snappy-devel
```

## Building the Project

1. **Clone or navigate to the project directory:**

```bash
git clone git@github.com:dstuecken/bitcoin-block-file-reader.git
cd bitcoin-block-file-reader
```

2. **Create and enter the build directory:**

```bash
mkdir build
cd build
```

3. **Configure the project with CMake:**

```bash
cmake ..
```

4. **Compile the project:**

```bash
make
```

The executable `bitcoin-index-parser` will be created in the build directory.

### Clean Build (if needed)

If you encounter build issues, try a clean rebuild:

```bash
rm -rf build
mkdir build
cd build
cmake ..
make
```

## Usage

### Basic Commands

```bash
# Show help
./bitcoin-index-parser --help

# Get block by hash
./bitcoin-index-parser getblock <block-hash> [options]

# Get block count
./bitcoin-index-parser getblockcount

# Get raw transaction
./bitcoin-index-parser getrawtransaction <txid> [verbose]

# Get index info
./bitcoin-index-parser getindexinfo

# Get block at specific height
./bitcoin-index-parser height <block-number> [options]
```

### Options

- `--data-dir <path>` - Bitcoin data directory (default: current directory)
- `--help` - Show help message

### Examples

**Get block by hash:**

```bash
./bitcoin-index-parser getblock 0000000000000000000091cfcd4f7ee65aa530e55aae5d66760c50d540ef6520 --data-dir /path/to/bitcoin/data
```

**Get block at height:**

```bash
./bitcoin-index-parser height 868130 --data-dir /path/to/bitcoin/data
```

**List blocks:**

```bash
./bitcoin-index-parser listblocks [start end] [--count N] --data-dir /path/to/bitcoin/data
```

**Get raw transaction:**

```bash
./bitcoin-index-parser getrawtransaction 4a3da96ae0451ad459cdece9a21bdb1f391b3e88dbcc173fca94f72c8317b748 --verbose
```

**Get block count:**

```bash
./bitcoin-index-parser getblockcount
```

## Configuration

### Setting Bitcoin Data Directory

The tool needs access to Bitcoin blockchain data. You can specify the data directory using multiple methods (in order of precedence):

1. **Command-line option (highest priority):**

```bash
./bitcoin-index-parser getblock <hash> --data-dir /path/to/bitcoin/data
```

2. **Configuration file:**
Create a `bitcoin-parser.conf` file in the current directory:

```bash
# Copy the example file
cp bitcoin-parser.conf.example bitcoin-parser.conf

# Edit the file to set your data directory
datadir=~/Library/Application Support/Bitcoin/
```

3. **Default location (lowest priority):**
If no configuration is found, the tool will look in the current directory.

### Configuration File Format

The configuration file uses a simple key=value format:

```ini
# Bitcoin Block Parser Configuration File
# Lines starting with # are comments

# Set your Bitcoin data directory
datadir=/path/to/bitcoin/data

# You can use ~ for home directory expansion
datadir=~/.bitcoin/

# Or use full paths
datadir=/Users/username/Library/Application Support/Bitcoin/
```

### Typical Bitcoin Data Locations

- **Linux:** `~/.bitcoin/`
- **macOS:** `~/Library/Application Support/Bitcoin/`
- **Windows:** `%APPDATA%\Bitcoin\`

## Output Format

The tool outputs JSON with detailed block information:

```json
{
  "id": "0000000000000000000091cfcd4f7ee65aa530e55aae5d66760c50d540ef6520",
  "height": 868130,
  "version": 738197504,
  "timestamp": 1730311342,
  "tx_count": 3163,
  "size": 1669590,
  "weight": 3990320,
  "merkle_root": "3b8e60815b4b0c634f921f0d2e469e4c12c60a8b98af98b215a629e88fa5b230",
  "previousblockhash": "000000000000000000029242c733f9100808e9b8892d2bee5bfe107bf25faec9",
  "mediantime": 1730311342,
  "nonce": 1608423823,
  "bits": 386724136,
  "difficulty": 95674163280100.2
}
```

## Troubleshooting

### Common Issues

**LevelDB not found:**

```
CMake Error: Could not find LevelDB
```

Solution: Install LevelDB using your system's package manager.

**Compilation errors:**

- Ensure you have a C++17 compatible compiler
- Try a clean rebuild
- Check that all dependencies are properly installed

**"Failed to initialize block index database":**

- Ensure the Bitcoin data directory path is correct
- Check that the block index database exists at `<data-dir>/blocks/index/`
- Verify you have read permissions for the Bitcoin data directory

**"Block not found in index":**

- The block may not exist in the blockchain
- Verify the block hash is correct
- Ensure your Bitcoin node has synced the block

### Performance Notes

- Initial block index building can take time for large blockchains
- Subsequent queries are fast once the index is loaded
- **Lazy Loading**: The tool now uses lazy initialization, meaning it only opens the databases required for the specific command. For example, `getrawtransaction` will not open the large block index database, significantly improving startup time.
- The tool caches block index data for efficient repeated queries

## Technical Details

### Bitcoin Core Compatibility

This parser is designed to be fully compatible with Bitcoin Core's internal data structures and follows the same serialization formats used by Bitcoin Core itself.

### Security Considerations

- This tool is read-only and does not modify any Bitcoin data
- It safely handles malformed block data and database corruption
- No network connections or wallet functionality included

## License

This project follows Bitcoin Core's approach to blockchain data parsing and is provided for educational and analysis purposes under the MIT License.
