import Foundation

protocol Shelving {
    func place(_ book: String)
}

struct Book {
    let title: String
}

final class Shelf: Shelving {
    private var books: [Book] = []

    init(books: [Book]) {
        self.books = books
    }

    func place(_ book: String) {
        books.append(Book(title: book))
    }
}

extension Shelf {
    var count: Int {
        books.count
    }
}

enum Genre {
    case fiction, poetry
}
