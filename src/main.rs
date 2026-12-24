use std::io::Write;

struct Note {
    key: String,
    content: String,
}

fn prompt(text: &str) -> String {
    print!("{} ", text);
    std::io::stdout().flush().expect("Failed to flush stdout");

    let mut response = String::new();
    std::io::stdin()
        .read_line(&mut response)
        .expect("Failed to read line");

    response.trim_end().to_string()
}

fn main() {
    let mut all_notes: Vec<Note> = Vec::new();
    loop {
        println!("\n1. Add a note");
        println!("2. View all notes");
        println!("3. Quit");    
        let option_str = prompt("Select an option:");
        let option: u32 = option_str.trim().parse().expect("Please type a number!");
        match option {
            1 => {
                let key = (all_notes.len() + 1).to_string();
                let content = prompt("Enter the note content:");
                all_notes.push(Note { key, content});
                println!("Note added.");
            }
            2 => {
                if all_notes.is_empty() {
                    println!("No notes.");
                } else {
                    println!("\nNote Store:");
                    for note in all_notes.iter() {
                        println!("{}. {}", note.key, note.content);
                    }
                }
            }
            3 => {
                println!("Goodbye!");
                break;
            }
            _ => println!("Invalid option")
        }
    }
}
