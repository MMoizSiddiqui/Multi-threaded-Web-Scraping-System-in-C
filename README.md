# Multi-threaded Web Scraping System

A C-based web scraping system developed to demonstrate core **Operating Systems concepts** through a practical application. The project combines process management, inter-process communication, multithreading, synchronization, concurrent web scraping, HTML parsing, and CSV-based data processing.

The system scrapes product names and prices from multiple web pages concurrently and provides a menu-driven interface for filtering and analyzing the collected data.

## Features

- User authentication using a child process and IPC pipe.
- Password input without echoing the password on screen.
- Producer-Consumer architecture for concurrent scraping.
- Four consumer threads for parallel web scraping.
- Web requests using **libcurl**.
- HTML parsing and XPath extraction using **libxml2**.
- Mutex-based synchronization for shared data.
- Semaphore-based coordination between producer and consumer threads.
- Scraped product data stored in separate CSV files.
- Price-range filtering.
- Lowest-price product detection.
- Highest-price product detection.
- Complete product display.
- Error handling for file, CURL, and memory-related operations.
- Resource cleanup before program termination.

## Operating Systems Concepts

This project demonstrates the following OS concepts:

### Process Management

The program creates a child process using `fork()`. The child handles authentication while the parent waits for the authentication result before starting the scraping system.

### Inter-Process Communication

A Unix pipe is used for communication between the child and parent processes. If authentication fails, the child sends a failure signal through the pipe and the parent terminates.

### Multithreading

The system uses POSIX threads (`pthread`) to perform scraping concurrently. One producer thread reads the scraping configuration, while four consumer threads process scraping tasks in parallel.

### Producer-Consumer Problem

The producer reads URLs and XPath expressions from `urls1.txt` and places them into the shared task structure. Consumer threads retrieve these tasks and perform the actual web scraping.

### Mutex Synchronization

Mutex locks protect shared variables and data structures from race conditions. They are used when accessing task indexes, processed URL counts, and shared result information.

### Semaphores

A semaphore coordinates the producer and consumer threads by controlling when consumer threads can access available scraping tasks.

### Parallel Processing

The scraping workload is distributed among multiple consumer threads, allowing multiple pages to be processed concurrently instead of sequentially.

## System Workflow

```text
                    ┌─────────────────────┐
                    │       Program       │
                    │      Start-up       │
                    └──────────┬──────────┘
                               │
                               ▼
                    ┌─────────────────────┐
                    │    Create Pipe      │
                    │      + fork()       │
                    └──────────┬──────────┘
                               │
                 ┌─────────────┴─────────────┐
                 │                           │
                 ▼                           ▼
        ┌─────────────────┐         ┌─────────────────┐
        │  Child Process  │         │  Parent Process │
        │ Authentication  │         │     wait()      │
        └────────┬────────┘         └────────┬────────┘
                 │                           │
                 │ Authentication result     │
                 └──────────────┬────────────┘
                                ▼
                     ┌─────────────────────┐
                     │ Initialize libcurl  │
                     │    + semaphore      │
                     └──────────┬──────────┘
                                ▼
                     ┌─────────────────────┐
                     │   Producer Thread   │
                     │     Read URLs       │
                     └──────────┬──────────┘
                                │
                                ▼
                     ┌─────────────────────┐
                     │   Shared Task Data  │
                     │  Mutex Protection   │
                     └──────────┬──────────┘
                                │
              ┌─────────────────┼─────────────────┐
              ▼                 ▼                 ▼
       ┌────────────┐    ┌────────────┐    ┌────────────┐
       │ Consumer 1 │    │ Consumer 2 │    │ Consumer 3 │ ...
       │  Scraping  │    │  Scraping  │    │  Scraping  │
       └─────┬──────┘    └─────┬──────┘    └─────┬──────┘
             │                 │                 │
             └─────────────────┼─────────────────┘
                               ▼
                     ┌─────────────────────┐
                     │  HTML + XPath Data  │
                     │     Extraction      │
                     └──────────┬──────────┘
                                ▼
                     ┌─────────────────────┐
                     │    CSV Files        │
                     │ name,price          │
                     └──────────┬──────────┘
                                ▼
                     ┌─────────────────────┐
                     │     Main Menu       │
                     ├─────────────────────┤
                     │ 1. Price Filter     │
                     │ 2. Lowest Price     │
                     │ 3. Highest Price    │
                     │ 4. Display Products │
                     │ 0. Exit             │
                     └─────────────────────┘
```

## Technologies Used

| Technology | Purpose |
|---|---|
| C | Main programming language |
| POSIX Threads (`pthread`) | Multithreading |
| `fork()` | Process creation |
| `pipe()` | Inter-process communication |
| `wait()` | Process synchronization |
| Semaphores | Producer-Consumer synchronization |
| Mutexes | Protection of shared data |
| libcurl | HTTP requests and web-page retrieval |
| libxml2 | HTML parsing |
| XPath | Product and price extraction |
| GCC | Compilation |
| Linux | Target operating-system environment |
| Visual Studio Code | Development environment |
| Make | Build automation |

## Project Structure

```text
.
├── osProject.c
├── urls1.txt
├── Makefile
├── README.md
└── *.csv
```

### `osProject.c`

Contains the complete implementation, including:

- Authentication
- Process creation
- IPC
- Producer thread
- Consumer threads
- Web scraping
- HTML/XPath parsing
- CSV generation
- Price filtering
- Lowest/highest price analysis
- Product display
- Resource cleanup

The implementation defines a maximum of **4 consumer threads** and supports up to **16 product/task entries**. 

### `urls1.txt`

Contains the website URL and XPath expressions used by the scraper.

Example format:

```text
website_name,URL,product_name_XPath,product_price_XPath
```

The supplied configuration uses the Scrapeme Pokémon product pages and XPath expressions for product names and prices.

Example:

```text
scrapeme1,https://scrapeme.live/product-category/pokemon/,//h2[@class='woocommerce-loop-product__title'],//span[@class='woocommerce-Price-amount amount']
```

### `Makefile`

The Makefile is provided to simplify building the project.

## Configuration Input

Each entry in `urls1.txt` contains four comma-separated values:

1. Website name
2. Website URL
3. XPath expression for the product name
4. XPath expression for the product price

The current project configuration contains four Scrapeme Pokémon category pages.

## Authentication

The program starts with a login screen.

The implementation contains four configured usernames and a common password:

```text
Username:
23k-2080
23p-0658
23k-2024
23k-2037

Password:
pass
```

> These credentials are part of the project source code and are intended for the project demonstration only. They should not be treated as production authentication.

The password is entered using terminal settings that disable input echo.

After successful authentication, the parent process continues with the scraping workflow.

## Building the Project

### Prerequisites

A Linux environment with the following installed components is recommended:

- GCC
- GNU Make
- pthread development support
- libcurl development package
- libxml2 development package

On Ubuntu/Debian-based systems, the required development packages can be installed with:

```bash
sudo apt update
sudo apt install gcc make libcurl4-openssl-dev libxml2-dev
```

### Using Make

If the provided Makefile contains the required build configuration, run:

```bash
make
```

Then run the generated executable:

```bash
./osProject
```

To remove generated build files, if supported by the Makefile:

```bash
make clean
```

### Manual Compilation

A typical GCC compilation command for this project is:

```bash
gcc osProject.c -o osProject -lcurl -lxml2 -lpthread
```

Depending on the installed libxml2 configuration, the compiler may require the package's include and library flags, for example:

```bash
gcc osProject.c -o osProject $(pkg-config --cflags --libs libxml-2.0) -lcurl -lpthread
```

## Running the System

Run the executable from the directory containing `urls1.txt`:

```bash
./osProject
```

The program will:

1. Initialize the process and communication pipe.
2. Start the authentication process.
3. Validate the username and password.
4. Initialize CURL and synchronization primitives.
5. Start the producer thread.
6. Start four consumer threads.
7. Scrape the configured web pages concurrently.
8. Save product data into CSV files.
9. Display the analysis menu.

## Menu Options

After scraping is complete, the following options are available:

```text
1 - DISPLAY MAXIMUM RANGE PRODUCT
2 - LOWEST PRICE PRODUCT
3 - HIGHEST PRICE PRODUCT
4 - DISPLAY PRODUCT
0 - EXIT
```

### 1. Display Products Within a Price Range

The user enters a maximum price.

The program creates multiple threads to process the generated CSV files and displays products whose prices are less than or equal to the selected range.

Example:

```text
Enter Price Range: 15

Product: Bulbasaur, Price: 12.50
Product: Charmander, Price: 14.99
Product: Squirtle, Price: 13.75
```

### 2. Lowest Price Product

The program searches the scraped CSV files and identifies the product with the lowest price.

Example:

```text
LOWEST PRODUCT

Product: Diglett, Price: 8.99
```

### 3. Highest Price Product

The program searches the scraped CSV files and identifies the product with the highest price.

Example:

```text
HIGHEST PRODUCT

Product: Mewtwo, Price: 45.50
```

### 4. Display Products

Displays the products and prices stored in the generated CSV files.

Example:

```text
WEBSITE NAME : scrapeme1.csv

PRODUCT NAME        PRODUCT PRICE

Product: Bulbasaur, Price: £12.50
Product: Charmander, Price: £14.99
```

## Generated CSV Files

Each successfully processed website produces a separate CSV file.

The CSV format is:

```csv
name,price
Product Name,Product Price
```

For example:

```csv
name,price
Bulbasaur,£12.50
Charmander,£14.99
```

The output filenames are generated from the website names specified in `urls1.txt`, such as:

```text
scrapeme1.csv
scrapeme2.csv
scrapeme3.csv
scrapeme4.csv
```

## Concurrency Design

The scraping stage follows a Producer-Consumer architecture.

### Producer

The producer thread:

- Opens `urls1.txt`.
- Reads each configuration line.
- Extracts the website name, URL, product XPath, and price XPath.
- Stores the information in the shared task structure.
- Updates the number of URLs/tasks to process.
- Signals consumer threads using the semaphore.

### Consumers

Four consumer threads:

- Wait for available tasks.
- Retrieve task information.
- Perform HTTP requests using CURL.
- Parse returned HTML.
- Evaluate XPath expressions.
- Extract product names and prices.
- Write the results into CSV files.

### Synchronization

Mutexes are used to protect shared variables such as task indexes and processed URL counters.

The semaphore controls the availability of tasks between the producer and consumer threads.

This design allows multiple pages to be scraped concurrently while coordinating access to shared resources.

## Data Processing Threads

After scraping, the program creates additional threads for menu operations.

The same thread-based approach is used for:

- Price filtering
- Lowest-price calculation
- Highest-price calculation
- Product display

Shared results such as the lowest and highest prices are protected using mutex synchronization.

## Performance

According to the project report, the measured comparison was:

| Approach | Approx. Time |
|---|---:|
| Sequential scraping | ~6 seconds |
| Parallel scraping | ~1.5 seconds |
| Approximate speedup | ~4× |

The report attributes the improvement to parallelizing the scraping workload across multiple threads.

## Error Handling

The implementation includes handling for several failure conditions:

- Failure to open `urls1.txt`
- CURL initialization failure
- CURL request errors
- Memory allocation failure during HTML retrieval
- Failure to open CSV output files
- Failure to open generated CSV files
- Thread creation/join failures

The project also frees allocated product strings and performs CURL/semaphore cleanup before termination.

## Use Cases

Although the project uses Pokémon products as its demonstration dataset, the design can be applied to other structured web-scraping scenarios where the target website exposes predictable HTML elements.

Potential use cases demonstrated in the report include:

- Product price comparison
- Inventory monitoring
- Competitor price monitoring
- Market research
- Price trend analysis

## Project Limitations

The current implementation is primarily an academic demonstration of OS concepts.

Some implementation characteristics to be aware of:

- Website structure changes may require updating XPath expressions.
- The number of configured tasks/products is limited by compile-time constants.
- Authentication credentials are hard-coded for demonstration.
- The scraper expects the configured HTML structure and XPath expressions to remain valid.
- CSV parsing uses simple delimiters and is not designed for arbitrary CSV quoting/escaping.
- The application is designed around a Linux/POSIX environment because it uses `fork()`, pipes, POSIX threads, semaphores, and terminal controls.

## Learning Outcomes

This project provides practical experience with:

- Process creation and management
- Inter-process communication
- POSIX threads
- Producer-Consumer synchronization
- Mutex locks
- Semaphores
- Race-condition prevention
- Concurrent programming
- HTTP communication
- HTML parsing
- XPath queries
- File handling
- CSV data processing
- Dynamic memory management
- Build automation with Make

## References

- Scrapeme Live — Pokémon products: https://scrapeme.live/product-category/pokemon/
- libcurl Documentation: https://curl.se/libcurl/
- libxml2 Documentation: http://xmlsoft.org/

## Project Context

**Project:** Multi-threaded Web Scraping System  
**Language:** C  
**Course Context:** Operating Systems  
**Primary Concepts:** Processes, IPC, Threads, Synchronization, Producer-Consumer, Concurrent Web Scraping
