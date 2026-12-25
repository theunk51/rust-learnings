use std::println;

// derive: allows a custom type to use Rust implentations of common things like Eq, Clone, Hash, etc.
// These implementations can be overridden.
// debug: allows custom types, classes, structs, and enums to be printable in a formated string
#[derive(Debug)]
pub struct Note {
    pub key: String,
    pub content: String,
}
pub struct Topic {
    pub name: String,
    pub notes: Vec<Note>,
}

// impl: defines a set a methods that an instance of the Topic struct can invoke
// str: does not own the data that is contains; it is a borrowed reference
impl Topic {
    pub fn new(name: &str) -> Self {
        Self { name: name.to_string(), notes: Vec::new() }
    }

    pub fn create_note(&mut self, content: String) {
        let key = (self.notes.len() + 1).to_string();
        self.notes.push(Note { key, content });
    }

    pub fn print_notes(&self) {
        if self.notes.is_empty() {
            println!("\t(No notes in this topic)");
            return
        }
        for note in self.notes.iter() {
            println!("\t{}. {}", note.key, note.content);
        }
    }
}