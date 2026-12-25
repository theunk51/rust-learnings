use std::{io::Write};
mod notebook;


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
    let mut all_topics: Vec<notebook::Topic> = Vec::new();
    let seed_data = [("rust", 3), ("sql", 2), ("os", 1)];
    for (topic_name, note_count) in seed_data {
        let mut topic = notebook::Topic::new(topic_name);
        // there is a difference between .. (exclusive) and ..= (inclusive)
        // that's actually kinda cool
        for i in 1..=note_count {
            topic.create_note(format!("{topic_name} note {i}"));
        }
        all_topics.push(topic);
    }
    

    loop {
        println!("\n1. Add a note (creates a topic if new)");
        println!("2. View a topic's notes");
        println!("3. List all topics");
        println!("4. View all notes");
        // println!("Todo: About") --> displays to number of notes, file size, num topics, lifetime
        println!("5. Quit");    
        let option_str = prompt("Select an option:");
        let option: u32 = option_str.trim().parse().expect("Please type a number!");
        match option {
            1 => {
                let topic_name = prompt("Enter the topic name:");
                let content = prompt("Enter the note content:");

                // iter_mut() returns a mutable reference of the iterator result
                let topic_ref = match all_topics.iter_mut().find(|t| t.name == topic_name) {
                    Some(existing) => existing,
                    None => {
                        all_topics.push(notebook::Topic::new(&topic_name));
                        all_topics.last_mut().unwrap()
                    }
                };

                topic_ref.create_note(content);
                println!("Note added.");
            }
            2 => {
                if all_topics.is_empty() {
                    println!("No notes or topics.")
                } else {
                    for (i, topic) in all_topics.iter().enumerate() {
                        println!("{}. {}", i+1, topic.name);
                    }
                    
                    let topic_index = loop {
                        // vector indexes can only be usize, so parse::<usize>() casts the OK result to an usize
                        let input = prompt("Select a topic to view:").parse::<usize>();
                        match input {
                            Ok(num) => {
                                if num >= 1 && num <= all_topics.len() {
                                    // b/c an expression is given, break acts like a return
                                    break num - 1; 
                                }
                            }
                            _ => {
                                println!("Please enter a number between 1 and {}.", all_topics.len());
                            }
                        }
                    };

                    let selected_topic = &all_topics[topic_index];
                    println!("\nTopic: {}", selected_topic.name);
                    selected_topic.print_notes();
                }
            }
            3 => {
                 if all_topics.is_empty() {
                    println!("No notes or topics.")
                } else {
                    for (i, topic) in all_topics.iter().enumerate() {
                        let count = topic.notes.len();
                        let label = if count == 1 { "note" } else { "notes" };
                        println!("{:>2}. {:<20} {:>3} {}", i+1, topic.name, count, label);
                    }
                }
            }
            4 => {
                if all_topics.is_empty() {
                    println!("No notes or topics.")
                } else {
                    for topic in all_topics.iter() {
                        println!("\nTopic: {}", topic.name);
                        topic.print_notes();
                    }
                }
            }
            5 => {
                println!("Goodbye!");
                break;
            }
            _ => println!("Invalid option")
        }
    }
}
