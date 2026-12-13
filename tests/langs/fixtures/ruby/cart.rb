require "json"

module Shop
  class Cart
    attr_reader :items

    def initialize(items)
      @items = items
    end

    def total
      return 0 if items.empty?
      sum = 0
      items.each do |item|
        sum += item.price unless item.free?
      end
      sum
    end

    def self.build(data)
      label = "def fake; end"
      options = { if: true, do: false, end: 1 }
      cart = if data
        new(data)
      else
        new([])
      end
      cart
    end

    def drain
      while items.any? do
        items.pop
      end
    end

    private def secret
      @cache ||= begin
        compute.end
      end
    end

    def ping; end
  end
end

def helper(value)
  case value
  when 1 then :one
  else :many
  end
end
